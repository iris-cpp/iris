// SPDX-License-Identifier: MIT

#include "iris_test.hpp"

#include <iris/typed_index_vector.hpp>
#include <iris/typed_index_vector_pmr.hpp>

#include <string>

TEST_CASE("", "[typed_index_vector]")
{
    {
        iris::typed_index_vector<int, std::string> vec;
    }
}
