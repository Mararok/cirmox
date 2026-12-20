// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Util/DataObject.h>
#include <catch2/catch_test_macros.hpp>

namespace Cirmox::Tests
{
    struct FValidDataObject
    {
    };

    struct FUnregisteredDataObject
    {
    };

    struct FInvalidIdDataObject
    {
    };

    struct FWrongIdTypeDataObject
    {
    };

    struct FNonConstantIdDataObject
    {
    };

    struct FMissingTypeMappingDataObject
    {
    };

    struct FWrongTypeMappingDataObject
    {
    };

    inline constexpr DataObjectTypeId ValidTypeId = 100001;
    inline constexpr DataObjectTypeId MissingMappingTypeId = 100002;
    inline constexpr DataObjectTypeId WrongMappingTypeId = 100003;
}

namespace Cirmox
{
    template <>
    struct DataObjectTraits<Tests::FValidDataObject>
    {
        static constexpr DataObjectTypeId TypeId = Tests::ValidTypeId;
    };

    template <>
    struct DataObjectTypeTraits<Tests::ValidTypeId>
    {
        using Type = Tests::FValidDataObject;
    };

    template <>
    struct DataObjectTraits<Tests::FInvalidIdDataObject>
    {
        static constexpr DataObjectTypeId TypeId = DataObjectTypeIds::Invalid;
    };

    template <>
    struct DataObjectTraits<Tests::FWrongIdTypeDataObject>
    {
        static constexpr bool TypeId = true;
    };

    template <>
    struct DataObjectTraits<Tests::FNonConstantIdDataObject>
    {
        static inline const DataObjectTypeId TypeId = []()
        {
            volatile DataObjectTypeId Value = Tests::ValidTypeId;
            return Value;
        }();
    };

    template <>
    struct DataObjectTraits<Tests::FMissingTypeMappingDataObject>
    {
        static constexpr DataObjectTypeId TypeId = Tests::MissingMappingTypeId;
    };

    template <>
    struct DataObjectTraits<Tests::FWrongTypeMappingDataObject>
    {
        static constexpr DataObjectTypeId TypeId = Tests::WrongMappingTypeId;
    };

    template <>
    struct DataObjectTypeTraits<Tests::WrongMappingTypeId>
    {
        using Type = Tests::FValidDataObject;
    };
}

namespace Cirmox::Tests
{
    TEST_CASE ("Data object concept", "[Cirmox][Core][DataObject]")
    {
        {
            SECTION("Registered data object")
            { STATIC_REQUIRE(CDataObject<FValidDataObject>); }

            SECTION("Unregistered data object")
            { STATIC_REQUIRE_FALSE(CDataObject<FUnregisteredDataObject>); }

            SECTION("Invalid type identifier")
            { STATIC_REQUIRE_FALSE(CDataObject<FInvalidIdDataObject>); }

            SECTION("Incorrect type identifier type")
            { STATIC_REQUIRE_FALSE(CDataObject<FWrongIdTypeDataObject>); }

            SECTION("Non-constant type identifier")
            { STATIC_REQUIRE_FALSE(CDataObject<FNonConstantIdDataObject>); }

            SECTION("Missing reverse type mapping")
            { STATIC_REQUIRE_FALSE(CDataObject<FMissingTypeMappingDataObject>); }

            SECTION("Incorrect reverse type mapping")
            { STATIC_REQUIRE_FALSE(CDataObject<FWrongTypeMappingDataObject>); }

            SECTION("CV qualified data")
            {
                STATIC_REQUIRE(CDataObject<const FValidDataObject>);
                STATIC_REQUIRE(CDataObject<volatile FValidDataObject>);
                STATIC_REQUIRE(CDataObject<const volatile FValidDataObject>);
            }

            SECTION("Lvalue reference qualified data")
            {
                STATIC_REQUIRE(CDataObject<FValidDataObject&>);
                STATIC_REQUIRE(CDataObject<const FValidDataObject&>);
                STATIC_REQUIRE(CDataObject<volatile FValidDataObject&>);
                STATIC_REQUIRE(CDataObject<const volatile FValidDataObject&>);
            }

            SECTION("Rvalue reference qualified data")
            {
                STATIC_REQUIRE(CDataObject<FValidDataObject&&>);
                STATIC_REQUIRE(CDataObject<const FValidDataObject&&>);
                STATIC_REQUIRE(CDataObject<volatile FValidDataObject&&>);
                STATIC_REQUIRE(CDataObject<const volatile FValidDataObject&&>);
            }

            SECTION("Unsupported types")
            {
                STATIC_REQUIRE_FALSE(CDataObject<void>);
                STATIC_REQUIRE_FALSE(CDataObject<bool>);
                STATIC_REQUIRE_FALSE(CDataObject<int>);
                STATIC_REQUIRE_FALSE(CDataObject<float>);
                STATIC_REQUIRE_FALSE(CDataObject<double>);
                STATIC_REQUIRE_FALSE(CDataObject<int*>);
                STATIC_REQUIRE_FALSE(CDataObject<int[4]>);
                STATIC_REQUIRE_FALSE(CDataObject<FValidDataObject*>);
                STATIC_REQUIRE_FALSE(CDataObject<FValidDataObject[4]>);
            }

            SECTION("Qualified unregistered data")
            {
                STATIC_REQUIRE_FALSE(CDataObject<const FUnregisteredDataObject>);
                STATIC_REQUIRE_FALSE(CDataObject<volatile FUnregisteredDataObject>);
                STATIC_REQUIRE_FALSE(CDataObject<const volatile FUnregisteredDataObject>);

                STATIC_REQUIRE_FALSE(CDataObject<FUnregisteredDataObject&>);
                STATIC_REQUIRE_FALSE(CDataObject<const FUnregisteredDataObject&>);
                STATIC_REQUIRE_FALSE(CDataObject<volatile FUnregisteredDataObject&>);
                STATIC_REQUIRE_FALSE(CDataObject<const volatile FUnregisteredDataObject&>);

                STATIC_REQUIRE_FALSE(CDataObject<FUnregisteredDataObject&&>);
                STATIC_REQUIRE_FALSE(CDataObject<const FUnregisteredDataObject&&>);
                STATIC_REQUIRE_FALSE(CDataObject<volatile FUnregisteredDataObject&&>);
                STATIC_REQUIRE_FALSE(CDataObject<const volatile FUnregisteredDataObject&&>);
            }
        }
    }
}
