#ifndef IRIS_ZZ_UNITS_FORMAT_TRAITS_HPP
#define IRIS_ZZ_UNITS_FORMAT_TRAITS_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/units/traits.hpp>

#include <iris/fixed_string.hpp>
#include <iris/ratio.hpp>
#include <iris/type_traits.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <concepts>
#include <format>
#include <iterator>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include <cstddef> // IWYU pragma: keep
#include <cstdint>

namespace iris::units {

// Specialize this for a unit class to define `base_symbol`, the symbol of the unit
// without the prefix for its ratio (e.g., "m" for both meters and kilometers)
template<class Q, class CharT>
struct unit_format_traits;

template<class Q, class CharT = char>
concept has_unit_symbol =
    unit_class<Q> &&
    requires {
        unit_format_traits<std::remove_cvref_t<Q>, CharT>::base_symbol;
    };

namespace detail {

template<class CharT>
constexpr void append_integer(std::basic_string<CharT>& str, std::intmax_t value)
{
    std::array<char, std::numeric_limits<std::intmax_t>::digits10 + 2> buf;
    auto const result = std::to_chars(buf.data(), buf.data() + buf.size(), value);
    str.append(buf.data(), result.ptr);
}

template<class Q, class CharT>
[[nodiscard]] constexpr std::basic_string<CharT> make_unit_symbol()
{
    std::basic_string<CharT> str;

    if constexpr (requires { typename unit_traits<Q>::ratio_type; }) {
        using ratio_type = unit_traits<Q>::ratio_type::type;

        if constexpr (!iris::detail::si_prefix<ratio_type>.empty()) {
            std::ranges::copy(iris::detail::si_prefix<ratio_type>, std::back_inserter(str));

        } else if constexpr (!std::same_as<ratio_type, std::ratio<1>>) {
            str += CharT('[');
            detail::append_integer(str, ratio_type::num);
            if constexpr (ratio_type::den != 1) {
                str += CharT('/');
                detail::append_integer(str, ratio_type::den);
            }
            str += CharT(']');
        }
    }

    using traits = unit_format_traits<Q, CharT>;
    if constexpr (std::same_as<decltype(traits::base_symbol), CharT const>) {
        str += traits::base_symbol;
    } else {
        // Workaround for <https://gcc.gnu.org/bugzilla/show_bug.cgi?id=71962>
        std::ranges::copy(std::basic_string_view<CharT>(traits::base_symbol), std::back_inserter(str));
    }
    return str;
}

template<class Q, class CharT>
inline constexpr auto unit_symbol_storage = [] {
    basic_fixed_string<CharT, detail::make_unit_symbol<Q, CharT>().size()> storage;
    std::ranges::copy(detail::make_unit_symbol<Q, CharT>(), storage.begin());
    return storage;
}();

} // detail

template<class Q, class CharT = char>
    requires has_unit_symbol<Q, CharT>
inline constexpr std::basic_string_view<CharT> unit_symbol_v =
    detail::unit_symbol_storage<std::remove_cvref_t<Q>, CharT>;

// -------------------------------------------------------------------------

namespace detail {

struct to_format_count
{
    template<class T>
    [[nodiscard]] int operator()([[maybe_unused]] T const& value) const
    {
        if constexpr (numeric_integral<T>) {
            if (std::in_range<int>(value) && std::cmp_greater_equal(value, 0)) {
                return static_cast<int>(value);
            }
        }
        throw std::format_error("width and precision must be non-negative integers");
    }
};

// The width or the precision in a format specifier, which may refer to an argument
template<class CharT>
class format_count
{
public:
    using parse_context = std::basic_format_parse_context<CharT>;
    using iterator = parse_context::const_iterator;

    [[nodiscard]] constexpr iterator parse(iterator it, parse_context& ctx)
    {
        value_.reset();
        is_dynamic_ = it != ctx.end() && *it == CharT('{');
        if (is_dynamic_) ++it;

        for (; it != ctx.end() && CharT('0') <= *it && *it <= CharT('9'); ++it) {
            int const digit = static_cast<int>(*it - CharT('0'));
            if (value_.value_or(0) > (std::numeric_limits<int>::max() - digit) / 10) {
                throw std::format_error("number is too large in format specifier");
            }
            value_ = value_.value_or(0) * 10 + digit;
        }
        if (!is_dynamic_) return it;

        if (value_) {
            ctx.check_arg_id(static_cast<std::size_t>(*value_));
        } else {
            value_ = static_cast<int>(ctx.next_arg_id());
        }
        if (it == ctx.end() || *it != CharT('}')) {
            throw std::format_error("invalid argument id in format specifier");
        }
        return ++it;
    }

    [[nodiscard]] constexpr bool has_value() const noexcept { return value_.has_value(); }

    template<class Context>
    [[nodiscard]] int resolve(Context const& ctx) const
    {
        if (!is_dynamic_) return value_.value_or(0);

        auto const arg = ctx.arg(static_cast<std::size_t>(*value_));
        if constexpr (requires { arg.visit(to_format_count{}); }) {
            return arg.visit(to_format_count{});
        } else {
            return std::visit_format_arg(to_format_count{}, arg);
        }
    }

private:
    std::optional<int> value_;
    bool is_dynamic_ = false;
};

template<class Formatter, class CharT>
[[nodiscard]] constexpr Formatter make_formatter(std::basic_string_view<CharT> spec)
{
    std::basic_format_parse_context<CharT> ctx(spec);
    Formatter formatter;
    if (formatter.parse(ctx) != ctx.end()) {
        throw std::format_error("invalid format specifier for a unit");
    }
    return formatter;
}

// Applies the fill, the alignment, and the width to the whole text including the symbol,
// as the formatters in `<chrono>` do
template<class Q, class CharT>
class unit_formatter
{
    using string_type = std::basic_string<CharT>;
    using string_view_type = std::basic_string_view<CharT>;
    using value_formatter = std::formatter<value_type_t<Q>, CharT>;
    using string_formatter = std::formatter<string_view_type, CharT>;

public:
    using parse_context = std::basic_format_parse_context<CharT>;
    using iterator = parse_context::const_iterator;

    [[nodiscard]] constexpr iterator parse(parse_context& ctx)
    {
        auto it = unit_formatter::skip_fill_align(ctx.begin(), ctx.end());
        fill_align_ = {ctx.begin(), it};

        auto const flags = it;
        while (it != ctx.end() && unit_formatter::is_any_of(*it, "+- #0")) ++it;
        flags_ = {flags, it};

        it = width_.parse(it, ctx);

        precision_ = {};
        if (it != ctx.end() && *it == CharT('.')) {
            it = precision_.parse(it + 1, ctx);
            if (!precision_.has_value()) throw std::format_error("missing precision in format specifier");
        }

        auto const type = it;
        while (it != ctx.end() && *it != CharT('}')) ++it;
        type_ = {type, it};

        (void)detail::make_formatter<string_formatter>(fill_align_);
        (void)detail::make_formatter<value_formatter>(string_view_type(this->make_value_spec(0, 1)));
        return it;
    }

    template<class Context>
    Context::iterator format(Q const& q, Context& ctx) const
    {
        constexpr string_view_type symbol = unit_symbol_v<Q, CharT>;
        int const width = width_.resolve(ctx);

        bool const is_zero_padded = fill_align_.empty() && flags_.ends_with(CharT('0'));
        int const value_width = is_zero_padded ? width - static_cast<int>(symbol.size()) : 0;

        string_type spec;
        spec += CharT('{');
        spec += CharT(':');
        spec += this->make_value_spec(value_width, precision_.resolve(ctx));
        spec += CharT('}');

        string_type text;
        if constexpr (std::same_as<CharT, char>) {
            text = std::vformat(ctx.locale(), spec, std::make_format_args(q.value));
        } else {
            text = std::vformat(ctx.locale(), spec, std::make_wformat_args(q.value));
        }
        text += symbol;

        string_type padding(fill_align_);
        if (padding.empty()) padding += CharT('>');
        if (width > 0) detail::append_integer(padding, width);
        return detail::make_formatter<string_formatter>(string_view_type(padding)).format(string_view_type(text), ctx);
    }

private:
    [[nodiscard]] static constexpr bool is_any_of(CharT c, std::string_view chars) noexcept
    {
        for (char const candidate : chars) {
            if (c == CharT(candidate)) return true;
        }
        return false;
    }

    [[nodiscard]] static constexpr iterator skip_fill_align(iterator first, iterator last)
    {
        for (auto it = first; it != last && !unit_formatter::is_any_of(*it, "{}"); ++it) {
            if (!unit_formatter::is_any_of(*it, "<^>")) continue;

            // The fill itself may be an alignment character
            if (it == first && it + 1 != last && unit_formatter::is_any_of(it[1], "<^>")) ++it;
            return it + 1;
        }
        return first;
    }

    [[nodiscard]] constexpr string_type make_value_spec(int width, int precision) const
    {
        string_type spec;
        std::ranges::copy(flags_, std::back_inserter(spec));
        if (width > 0) detail::append_integer(spec, width);
        if (precision_.has_value()) {
            spec += CharT('.');
            detail::append_integer(spec, precision);
        }
        std::ranges::copy(type_, std::back_inserter(spec));
        return spec;
    }

    string_view_type fill_align_, flags_, type_;
    format_count<CharT> width_, precision_;
};

} // detail

} // iris::units

#endif
