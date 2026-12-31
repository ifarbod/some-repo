// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// the driver for `ib::json5`, see README.md

#include "../toml/measure.hpp"
#include "ib/alloc.hpp"
#include "ib/collections.hpp"
#include "json5.hpp"

using namespace ib;
using serde::Content;
using serde::Kind;

// MARK: the types, rust/src/main.rs has the same ones

/// any value, with the order of the keys
struct Any
{
    Content val{};

public:
    static void write(auto& ser, const Content& val)
    {
        switch (val.kind())
        {
            case Kind::None:
            case Kind::Datetime:
                return ser.serialize_unit();
            case Kind::Bool:
                return ser.serialize_bool(val.as_bool());
            case Kind::Int:
                return val.as_int().neg ? ser.serialize_num(*val.as_int().to<i64>())
                                        : ser.serialize_num(*val.as_int().to<u64>());
            case Kind::Float:
                return ser.serialize_num(val.as_float());
            case Kind::String:
                return ser.serialize_str(val.as_str());
            case Kind::Seq:
            {
                auto seq = ser.serialize_seq();
                for (const auto& item : val.seq())
                {
                    seq.serialize_element(Ref{item});
                }
                return;
            }
            case Kind::Map:
            {
                auto obj = ser.serialize_obj();
                for (const auto& entry : val.map())
                {
                    obj.serialize_entry(entry.key, Ref{entry.val});
                }
                return;
            }
        }
    }

    struct Ref
    {
        const Content& val;

        void serialize(auto& ser) const { Any::write(ser, val); }
    };

    void serialize(auto& ser) const { Any::write(ser, val); }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Any>
    {
        auto res = des.template deserialize_any<Content>();
        _TRY(res);
        return Any{res.unwrap_unchecked()};
    }
};

static void put_str(std::string& out, Str text)
{
    json_str(out, text.as_ptr(), text.len());
}

/// what the text of the value does not say: integers and floats are different, and floats are exact
static void dump(std::string& out, const Content& val)
{
    switch (val.kind())
    {
        case Kind::None:
        case Kind::Datetime:
            out += 'n';
            return;
        case Kind::Bool:
            out += val.as_bool() ? "true" : "false";
            return;
        case Kind::Int:
        {
            const auto text = string::format("i{}", val.as_int());
            out.append(text.as_str().ptr(), text.len());
            return;
        }
        case Kind::Float:
        {
            char buf[24];
            std::snprintf(
                buf, sizeof(buf), "f%llx", static_cast<unsigned long long>(__builtin_bit_cast(u64, val.as_float())));
            out += buf;
            return;
        }
        case Kind::String:
            return put_str(out, val.as_str());
        case Kind::Seq:
            out += '[';
            for (const auto& item : val.seq())
            {
                dump(out, item);
                out += ',';
            }
            out += ']';
            return;
        case Kind::Map:
            out += '{';
            for (const auto& entry : val.map())
            {
                put_str(out, entry.key.as_str());
                out += ':';
                dump(out, entry.val);
                out += ',';
            }
            out += '}';
            return;
    }
}

struct IgnoredUnit
{
    void serialize(auto& ser) const { ser.serialize_unit(); }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<IgnoredUnit>
    {
        _TRY(des.deserialize_ignored());
        return IgnoredUnit{};
    }
};

/// a map with any keys, in their order
template <typename K, typename V>
struct Pairs
{
    struct Entry
    {
        K key;
        V val;
    };

    Vec<Entry> entries{};

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        for (const auto& entry : entries)
        {
            obj.serialize_entry(entry.key, entry.val);
        }
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Pairs>
    {
        auto res = Pairs{};
        auto access_res = des.deserialize_dict();
        _TRY(access_res);
        auto access = access_res.unwrap_unchecked();
        auto entries_res = access.template for_each_entry<K, V>(
            [&](K key, V val) { res.entries.push(Entry{mem::move(key), mem::move(val)}); });
        _TRY(entries_res);
        return res;
    }
};

struct Bytes
{
    Vec<u8> val{};

public:
    void serialize(auto& ser) const { ser.serialize_bytes(val.as_slice()); }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Bytes>
    {
        auto res = des.deserialize_bytes();
        _TRY(res);
        return Bytes{res.unwrap_unchecked()};
    }
};

struct Shape
{
    usize index = 0;
    i32 a = 0;
    i32 b = 0;

    static constexpr Str VARIANTS[] = {"W", "X", "Y", "Z"};

public:
    void serialize(auto& ser) const
    {
        switch (index)
        {
            case 0:
            {
                auto obj = ser.serialize_struct_variant("W");
                obj.serialize_entry("a", a);
                obj.serialize_entry("b", b);
                return;
            }
            case 1:
            {
                auto seq = ser.serialize_tuple_variant("X");
                seq.serialize_element(a);
                seq.serialize_element(b);
                return;
            }
            case 2:
                return ser.serialize_newtype_variant("Y", a);
            default:
                return ser.serialize_unit_variant("Z");
        }
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Shape>
    {
        auto access_res = des.deserialize_enum("Shape", VARIANTS);
        _TRY(access_res);
        auto access = access_res.unwrap_unchecked();
        auto res = Shape{access.index()};
        if (res.index == 0)
        {
            _TRY(access.struct_variant({"W"}, serde::field("a", res.a), serde::field("b", res.b)));
        }
        else if (res.index == 1)
        {
            auto val = access.template tuple_variant<i32, i32>();
            _TRY(val);
            tie(res.a, res.b) = val.unwrap_unchecked();
        }
        else if (res.index == 2)
        {
            auto val = access.template newtype_variant<i32>();
            _TRY(val);
            res.a = val.unwrap_unchecked();
        }
        else
        {
            _TRY(access.unit_variant());
        }
        return res;
    }
};

struct Config
{
    String name{};
    i32 count = 0;
    Option<f64> ratio{};
    Vec<Any> items{};
    Option<Shape> shape{};
    char32_t tag = 0;

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("name", name);
        obj.serialize_entry("count", count);
        obj.serialize_entry("ratio", ratio);
        obj.serialize_entry("items", items);
        obj.serialize_entry("shape", shape);
        obj.serialize_entry("a tag", tag);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Config>
    {
        auto res = Config{};
        _TRY(serde::deserialize_struct(des, serde::StructInfo{"Config"}, serde::field("name", res.name),
            serde::field("count", res.count), serde::field("ratio", res.ratio), serde::field("items", res.items),
            serde::field("shape", res.shape), serde::field("a tag", res.tag).with_default()));
        return res;
    }
};

struct Strict
{
    u8 a = 0;
    Tuple<bool, f32> b{};

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("a", a);
        obj.serialize_entry("b", b);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Strict>
    {
        auto res = Strict{};
        _TRY(serde::deserialize_struct(
            des, serde::StructInfo{"Strict", true}, serde::field("a", res.a), serde::field("b", res.b)));
        return res;
    }
};

struct Row
{
    i64 id = 0;
    String name{};
    Vec<i64> values{};
    Vec<f64> ratios{};

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("id", id);
        obj.serialize_entry("name", name);
        obj.serialize_entry("values", values);
        obj.serialize_entry("ratios", ratios);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Row>
    {
        auto res = Row{};
        _TRY(serde::deserialize_struct(des, serde::StructInfo{"Row"}, serde::field("id", res.id),
            serde::field("name", res.name), serde::field("values", res.values), serde::field("ratios", res.ratios)));
        return res;
    }
};

struct Data
{
    Vec<Row> rows{};

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("rows", rows);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Data>
    {
        auto res = Data{};
        _TRY(serde::deserialize_struct(des, serde::StructInfo{"Data"}, serde::field("rows", res.rows)));
        return res;
    }
};

/// a type that has itself in it
struct Tree
{
    Option<Box<Tree>> next{};
    Vec<Tree> items{};

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("next", next);
        obj.serialize_entry("items", items);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Tree>
    {
        auto res = Tree{};
        _TRY(serde::deserialize_struct(des, serde::StructInfo{"Tree"}, serde::field("next", res.next).with_default(),
            serde::field("items", res.items).with_default()));
        return res;
    }
};

// MARK: nested

/// parses and writes a value with a depth of `depth`, too much for the stack is a crash
static void nested(const std::string& kind, int depth)
{
    const auto open = std::string(kind == "seq" ? "[" : kind == "map" ? "{a:" : kind == "tree" ? "{next:" : "{items:[");
    const auto close = std::string(kind == "seq" ? "]" : kind == "items" ? "]}" : "}");
    auto text = std::string{};
    for (auto i = 0; i < depth; ++i)
    {
        text += open;
    }
    text += kind == "seq" ? "[]" : "{}";
    for (auto i = 0; i < depth; ++i)
    {
        text += close;
    }
    const auto input = Str{text.data(), text.size()};
    const auto run = [&]<typename T>(const T&)
    {
        const auto val = json5::from_str<T>(input).unwrap();
        std::printf("%zu\n", std::size_t{json5::to_string(val).unwrap().len()});
    };
    kind == "seq" || kind == "map" ? run(Any{}) : run(Tree{});
}

// MARK: diff

/// the value as JSON5, or the error
template <typename T>
static void show(std::string& out, const char* name, Str text)
{
    out += std::string(",\"") + name + "\":";
    const auto val = json5::from_str<T>(text);
    if (val.is_err())
    {
        return put_str(out, string::format("error: {}", *val.as_err()).as_str());
    }
    const auto res = json5::to_string(*val.as_ok());
    put_str(out,
        (res.is_ok() ? string::format("ok: {}", *res.as_ok()) : string::format("cannot be written: {}", *res.as_err()))
            .as_str());
}

static void diff(std::string& out, const std::string& input)
{
    const auto text = Str{input.data(), input.size()};
    if (str::validate_utf8(text.as_bytes()))
    {
        out += "{}";
        return;
    }
    auto dumped = std::string{};
    if (const auto val = json5::from_str<Any>(text); val.is_ok())
    {
        dump(dumped, val.as_ok()->val);
    }
    out += "{\"dump\":";
    json_str(out, dumped);
    out += ",\"ignored\":";
    const auto ignored = json5::from_str<serde::IgnoredAny>(text);
    put_str(out, (ignored.is_ok() ? String{} : string::format("{}", *ignored.as_err())).as_str());

    show<Any>(out, "any", text);
    show<Unit>(out, "unit", text);
    show<bool>(out, "bool", text);
    show<i8>(out, "i8", text);
    show<u8>(out, "u8", text);
    show<i32>(out, "i32", text);
    show<u32>(out, "u32", text);
    show<i64>(out, "i64", text);
    show<u64>(out, "u64", text);
    show<serde::i128>(out, "i128", text);
    show<serde::u128>(out, "u128", text);
    show<f32>(out, "f32", text);
    show<f64>(out, "f64", text);
    show<char32_t>(out, "char", text);
    show<String>(out, "string", text);
    show<Str>(out, "str", text);
    show<Bytes>(out, "bytes", text);
    show<Option<i32>>(out, "option", text);
    show<Option<String>>(out, "option string", text);
    show<Vec<i32>>(out, "seq", text);
    show<Vec<f64>>(out, "seq float", text);
    show<Vec<Option<bool>>>(out, "seq option", text);
    show<Vec<Shape>>(out, "seq shape", text);
    show<Tuple<i32, String>>(out, "tuple", text);
    show<Array<f64, 3>>(out, "array", text);
    show<Vec<Tuple<Any, Any>>>(out, "seq tuple", text);
    show<Shape>(out, "shape", text);
    show<Config>(out, "config", text);
    show<Strict>(out, "strict", text);
    show<Pairs<String, Any>>(out, "map", text);
    show<Pairs<Str, IgnoredUnit>>(out, "map str", text);
    show<Pairs<char32_t, i32>>(out, "map char", text);
    show<Pairs<bool, Any>>(out, "map bool", text);
    show<Pairs<i8, Any>>(out, "map i8", text);
    show<Pairs<u64, Any>>(out, "map u64", text);
    show<Pairs<serde::i128, Any>>(out, "map i128", text);
    show<Pairs<f64, Any>>(out, "map f64", text);
    show<Pairs<Unit, Any>>(out, "map unit", text);
    show<Pairs<Option<String>, Any>>(out, "map option", text);
    show<Pairs<Option<i32>, Any>>(out, "map option int", text);
    show<Pairs<Shape, Any>>(out, "map shape", text);
    show<Pairs<Bytes, Any>>(out, "map bytes", text);
    show<Pairs<Vec<i32>, Any>>(out, "map seq", text);
    show<Pairs<Tuple<i32, i32>, Any>>(out, "map tuple", text);
    show<Pairs<Array<i32, 2>, Any>>(out, "map array", text);
    show<Pairs<Pairs<String, i32>, Any>>(out, "map map", text);
    show<Pairs<Strict, Any>>(out, "map strict", text);
    out += '}';
}

/// one line for every 8 bytes: what `f32` and `f64` with these bits are written as
static void floats(const std::string& input)
{
    auto out = String{};
    for (std::size_t pos = 0; pos + 8 <= input.size(); pos += 8)
    {
        auto bits = u64{0};
        for (auto i = 0U; i < 8; ++i)
        {
            bits |= u64{static_cast<unsigned char>(input[pos + i])} << (8 * i);
        }
        const auto wide = json5::to_string(__builtin_bit_cast(f64, bits)).unwrap();
        const auto narrow = json5::to_string(__builtin_bit_cast(f32, u32(bits))).unwrap();
        out.push_str(string::format("{} {}\n", wide, narrow).as_str());
    }
    std::fwrite(out.as_ptr(), 1, out.len(), stdout);
}

/// one line for every scalar value: the classes that it is in, how it is escaped, and how it is in an error
static void chars()
{
    auto out = String{};
    for (auto c = char32_t{0}; c <= 0x10FFFF; ++c)
    {
        if (c >= 0xD800 && c <= 0xDFFF)
        {
            continue;
        }
        const bool classes[] = {json5::is_json5_whitespace(c), json5::is_json5_line_terminator(c),
            json5::is_json5_identifier_start(c), json5::is_json5_identifier(c)};
        for (const auto x : classes)
        {
            out.push(x ? U'1' : U'0');
        }
        for (const auto delimiter : {U'"', U'\''})
        {
            const auto escaped = json5::escape(delimiter, c);
            out.push(U' ');
            out.push_str(escaped ? *escaped : Str{});
        }
        auto text = String{};
        text.push(c);
        out.push_str(serde::Unexpected::string(text.as_str()).as_str()[{6, $}]);
        out.push(U'\n');
    }
    std::fwrite(out.as_ptr(), 1, out.len(), stdout);
}

// MARK: bench

static double run(const std::string& op, const std::string& input)
{
    const auto text = Str{input.data(), input.size()};
    if (op == "parse")
    {
        return measure([&] { return json5::from_str<Any>(text).unwrap(); });
    }
    if (op == "skip")
    {
        return measure([&] { return json5::from_str<serde::IgnoredAny>(text).unwrap(); });
    }
    if (op == "serialize")
    {
        const auto val = json5::from_str<Any>(text).unwrap();
        return measure([&] { return json5::to_string(val).unwrap(); });
    }
    if (op == "de")
    {
        return measure([&] { return json5::from_str<Data>(text).unwrap(); });
    }
    if (op == "ser")
    {
        const auto val = json5::from_str<Data>(text).unwrap();
        return measure([&] { return json5::to_string(val).unwrap(); });
    }
    return -1;
}

int main(int argc, char** argv)
{
    const auto mode = std::string(argc > 1 ? argv[1] : "");
    if (mode == "floats" && argc == 3)
    {
        floats(read_file(argv[2]));
        return 0;
    }
    if (mode == "nested" && argc == 4)
    {
        nested(argv[2], std::atoi(argv[3]));
        return 0;
    }
    if (mode == "chars")
    {
        chars();
        return 0;
    }
    return drive(argc, argv, diff, run);
}
