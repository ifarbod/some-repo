// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"
#include "ib/core/reflect.hpp"

namespace ib::reflect::test
{

IB_TEST(type_name)
{
    ib::assert_eq(reflect::type_name<decltype(0)>(), "int");
    ib::assert_eq(reflect::type_name<Str>(), "ib::str::Str");
    ib::assert_eq(reflect::type_name<Option<Str>>(), "ib::option::Option<ib::str::Str>");
}

enum class E
{
    A,
    B,
    C
};
IB_TEST(value_name)
{
    ib::assert_eq(reflect::value_name<E::A>(), "A");
    ib::assert_eq(reflect::value_name<E::B>(), "B");
    ib::assert_eq(reflect::value_name<E::C>(), "C");
}

}  // namespace ib::reflect::test
