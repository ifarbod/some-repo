// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/serde/json.hpp"

namespace ib::serde::json
{

auto decode_string(Str s) -> String
{
    auto buf = String{};
    buf.reserve(s.len());

    auto prev_char = ' ';
    for (auto c : s.as_bytes())
    {
        if (prev_char == '\\')
        {
            switch (c)
            {
                case '"':
                    buf.push('"');
                    break;
                case '\\':
                    buf.push('\\');
                    break;
                case 'n':
                    buf.push('\n');
                    break;
                case 'r':
                    buf.push('\r');
                    break;
                case 't':
                    buf.push('\t');
                    break;
                default:
                    buf.push(c);
                    break;
            }
            prev_char = ' ';
        }
        else if (c == '\\')
        {
            prev_char = '\\';
        }
        else
        {
            buf.push(c);
        }
    }
    return buf;
};

auto to_str(Error e) -> Str
{
    switch (e)
    {
        case Error::Success:
            return "json::Error::Success";
        case Error::InvalidToken:
            return "json::Error::InvalidToken";
        case Error::UnexpectedEof:
            return "json::Error::UnexpectedEof";
        case Error::ExpectedComma:
            return "json::Error::ExpectedComma";
        case Error::ExpectedColon:
            return "json::Error::ExpectedColon";
        case Error::ExpectedArrayBegin:
            return "json::Error::ExpectedArrayBegin";
        case Error::ExpectedArrayEnd:
            return "json::Error::ExpectedArrayEnd";
        case Error::ExpectedObjectBegin:
            return "json::Error::ExpectedObjectBegin";
        case Error::ExpectedObjectEnd:
            return "json::Error::ExpectedObjectEnd";
        case Error::InvalidNumber:
            return "json::Error::InvalidNumber";
        case Error::InvalidString:
            return "json::Error::InvalidString";
    }
    return "json::Error::Unknown";
}

void Serializer::write_variant(Str variant)
{
    this->write_tok(Token::ObjectBegin);
    this->serialize_str(variant);
    this->write_tok(Token::Colon);
}

auto Serializer::as_str() const -> Str
{
    return m_buf.as_str();
}

auto Serializer::into_string() && -> String
{
    return mem::move(m_buf);
}

void Serializer::write_tok(Token tok)
{
    switch (tok)
    {
        case Token::Comma:
            m_buf.write_str(", ");
            break;
        case Token::Colon:
            m_buf.write_str(": ");
            break;
        case Token::ArrayBegin:
            m_buf.write_str("[");
            break;
        case Token::ArrayEnd:
            m_buf.write_str("]");
            break;
        case Token::ObjectBegin:
            m_buf.write_str("{");
            break;
        case Token::ObjectEnd:
            m_buf.write_str("}");
            break;
        case Token::Null:
            m_buf.write_str("null");
            break;
        case Token::True:
            m_buf.write_str("true");
            break;
        case Token::False:
            m_buf.write_str("false");
            break;
        default:
            break;
    }
}

void Serializer::serialize_null()
{
    this->write_tok(Token::Null);
}

void Serializer::serialize_bool(bool val)
{
    const auto tok = val ? Token::True : Token::False;
    this->write_tok(tok);
}

void Serializer::serialize_num(trait::num_ auto val)
{
    fmt::write(m_buf, "{}", val);
}

template void Serializer::serialize_num(i8);
template void Serializer::serialize_num(i16);
template void Serializer::serialize_num(i32);
template void Serializer::serialize_num(i64);
template void Serializer::serialize_num(long);

template void Serializer::serialize_num(u8);
template void Serializer::serialize_num(u16);
template void Serializer::serialize_num(u32);
template void Serializer::serialize_num(u64);
template void Serializer::serialize_num(unsigned long);

template void Serializer::serialize_num(f32);
template void Serializer::serialize_num(f64);

void Serializer::serialize_str(Str val)
{
    fmt::write(m_buf, "\"{}\"", val);
}

void Serializer::serialize_char(char32_t val)
{
    auto buf = String{};
    buf.push(val);
    this->serialize_str(buf.as_str());
}

auto Serializer::serialize_tuple_variant(Str variant) -> SerializeSeq
{
    return SerializeSeq{*this, Option<Str>{variant}};
}

auto Serializer::serialize_struct_variant(Str variant) -> SerializeObj
{
    return SerializeObj{*this, Option<Str>{variant}};
}

auto Serializer::serialize_seq() -> SerializeSeq
{
    return SerializeSeq{*this};
}

auto Serializer::serialize_obj() -> SerializeObj
{
    return SerializeObj{*this};
}

SerializeSeq::SerializeSeq(Serializer& ser, Option<Str> variant) : m_ser{ser}, m_is_variant{variant.is_some()}
{
    m_is_variant ? m_ser.write_variant(*variant) : void();
    m_ser.write_tok(Token::ArrayBegin);
}

SerializeSeq::~SerializeSeq()
{
    m_ser.write_tok(Token::ArrayEnd);
    m_is_variant ? m_ser.write_tok(Token::ObjectEnd) : void();
}

void SerializeSeq::serialize_imp()
{
    if (m_count++ != 0)
    {
        m_ser.write_tok(Token::Comma);
    }
}

SerializeObj::SerializeObj(Serializer& ser, Option<Str> variant) : m_ser{ser}, m_is_variant{variant.is_some()}
{
    m_is_variant ? m_ser.write_variant(*variant) : void();
    m_ser.write_tok(Token::ObjectBegin);
}

SerializeObj::~SerializeObj()
{
    m_ser.write_tok(Token::ObjectEnd);
    m_is_variant ? m_ser.write_tok(Token::ObjectEnd) : void();
}

void SerializeObj::serialize_key(Str key)
{
    if (m_count++ != 0)
    {
        m_ser.write_tok(Token::Comma);
    }
    m_ser.serialize_str(key);
    m_ser.write_tok(Token::Colon);
}

auto Deserializer::from_str(Str buf) -> Deserializer
{
    auto res = Deserializer{};
    res.m_buf = buf;
    return res;
}

auto Deserializer::peek_tok() -> Result<Token>
{
    m_buf = m_buf.trim_start();

    if (m_buf.is_empty())
    {
        return Error::UnexpectedEof;
    }

    switch (const auto h = m_buf[0]; h)
    {
        case ',':
            return Token::Comma;
        case ':':
            return Token::Colon;
        case '[':
            return Token::ArrayBegin;
        case ']':
            return Token::ArrayEnd;
        case '{':
            return Token::ObjectBegin;
        case '}':
            return Token::ObjectEnd;
        case '"':
            return Token::String;
        case '+':
        case '-':
        case '.':
        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
            return Token::Number;
        case 'n':
            return Token::Null;
        case 't':
            return Token::True;
        case 'f':
            return Token::False;
        default:
            break;
    }
    return Error::InvalidToken;
}

auto Deserializer::next_tok() -> Result<Str>
{
    if (m_buf.is_empty())
    {
        return Error::UnexpectedEof;
    }

    auto read = [&](usize n) -> Result<Str>
    {
        if (m_buf.len() < n)
        {
            return Error::UnexpectedEof;
        }
        const auto a_b = m_buf.split_at(n);
        const auto a = a_b.get<0>();
        const auto b = a_b.get<1>();
        m_buf = b;
        return a;
    };

    auto string_len = [&] -> usize
    {
        if (m_buf.len() < 2)
        {
            return 0;
        }

        auto prev_escape = false;
        for (auto idx = 1U; idx < m_buf.m_len; ++idx)
        {
            const auto c = m_buf[idx];
            if (c == '"' && !prev_escape)
            {
                return idx + 1;
            }
            prev_escape = (c == '\\') ? !prev_escape : false;
        }
        return 0;
    };

    auto number_len = [&] -> usize
    {
        for (auto idx = 1U; idx < m_buf.m_len; ++idx)
        {
            const auto c = m_buf[idx];
            const auto is_num = ('0' <= c && c <= '9') || c == '+' || c == '-' || c == '.' || c == 'e' || c == 'E';
            if (!is_num)
            {
                return idx;
            }
        }
        return m_buf.m_len;
    };

    switch (m_buf[0])
    {
        default:
        {
            return Error::InvalidToken;
        }
        case '[':
        case ']':
        case '{':
        case '}':
        case ',':
        case ':':
        {
            return read(1);
        }
        case 'n':
        {
            if (!m_buf.starts_with("null"))
            {
                return Error::InvalidToken;
            }
            return read(4);
        }
        case 't':
        {
            if (!m_buf.starts_with("true"))
            {
                return Error::InvalidToken;
            }
            return read(4);
        }
        case 'f':
        {
            if (!m_buf.starts_with("false"))
            {
                return Error::InvalidToken;
            }
            return read(5);
        }
        case '"':
        {
            if (auto len = string_len(); len != 0)
            {
                return read(len);
            }
            return Error::InvalidString;
        }
        case '+':
        case '-':
        case '.':
        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
        {
            if (auto len = number_len(); len != 0)
            {
                return read(len);
            }
            return Error::InvalidNumber;
        }
    }
}

auto Deserializer::read_tok(Token expected) -> Result<>
{
    auto next_tok_res = this->peek_tok();
    _TRY(next_tok_res);
    if (const auto next_tok = next_tok_res.unwrap_unchecked(); next_tok != expected)
    {
        switch (expected)
        {
            case Token::Comma:
                return Error::ExpectedComma;
            case Token::Colon:
                return Error::ExpectedColon;
            case Token::ArrayBegin:
                return Error::ExpectedArrayBegin;
            case Token::ArrayEnd:
                return Error::ExpectedArrayEnd;
            case Token::ObjectBegin:
                return Error::ExpectedObjectBegin;
            case Token::ObjectEnd:
                return Error::ExpectedObjectEnd;
            default:
                return Error::InvalidToken;
        }
    }

    _TRY(this->next_tok());
    return Ok{};
}

auto Deserializer::deserialize_null() -> Result<>
{
    if (const auto tok = this->peek_tok(); tok != Token::Null)
    {
        return Error::InvalidToken;
    }
    _TRY(this->next_tok());
    return Ok{};
}

auto Deserializer::deserialize_bool() -> Result<bool>
{
    auto tok_res = this->peek_tok();
    _TRY(tok_res);
    const auto tok = tok_res.unwrap_unchecked();
    if (tok != Token::True && tok != Token::False)
    {
        return Error::InvalidToken;
    }
    _TRY(this->next_tok());

    const auto val = tok == Token::True;
    return {val};
}

auto Deserializer::deserialize_num() -> Result<Str>
{
    auto tok_res = this->peek_tok();
    _TRY(tok_res);
    if (const auto tok = tok_res.unwrap_unchecked(); tok != Token::Number)
    {
        return Error::InvalidNumber;
    }

    auto num_str_res = this->next_tok();
    _TRY(num_str_res);
    const auto num_str = num_str_res.unwrap_unchecked();
    return num_str;
}

auto Deserializer::deserialize_str() -> Result<Str>
{
    auto tok_res = this->peek_tok();
    _TRY(tok_res);
    if (const auto tok = tok_res.unwrap_unchecked(); tok != Token::String)
    {
        return Error::InvalidString;
    }
    auto str_res = this->next_tok();
    _TRY(str_res);
    const auto str = str_res.unwrap_unchecked();
    if (str.len() < 2)
    {
        return Error::InvalidString;
    }

    return str[{1, str.m_len - 1}];
}

auto Deserializer::deserialize_seq() -> Result<DeserializeSeq>
{
    _TRY(this->read_tok(Token::ArrayBegin));
    auto imp = DeserializeSeq{*this};
    return imp;
}

auto Deserializer::deserialize_obj() -> Result<DeserializeObj>
{
    _TRY(this->read_tok(Token::ObjectBegin));
    auto imp = DeserializeObj{*this};
    return imp;
}

auto Deserializer::deserialize_dict() -> Result<DeserializeObj>
{
    _TRY(this->read_tok(Token::ObjectBegin));
    auto imp = DeserializeObj{*this};
    return imp;
}

auto Deserializer::deserialize_struct(Str /* name */, Slice<const Str> /* fields */) -> Result<DeserializeObj>
{
    return this->deserialize_obj();
}

auto Deserializer::deserialize_enum(Str /* name */, Slice<const Str> variants) -> Result<DeserializeEnum>
{
    auto res = this->deserialize_content();
    _TRY(res);
    auto content = res.unwrap_unchecked();
    auto name = Option<Str>{};
    if (content.kind() == Kind::String)
    {
        name = Option<Str>{content.as_str()};
    }
    else if (content.kind() == Kind::Map && content.map().len() == 1)
    {
        name = Option<Str>{content.map()[0].key.as_str()};
    }
    for (auto i = usize{0}; name && i < variants.len(); ++i)
    {
        if (variants[i] == *name)
        {
            return DeserializeEnum{mem::move(content), i};
        }
    }
    return Error::InvalidToken;
}

auto Deserializer::deserialize_content() -> Result<Content>
{
    auto tok_res = this->peek_tok();
    _TRY(tok_res);
    switch (tok_res.unwrap_unchecked())
    {
        case Token::Null:
            _TRY(this->deserialize_null());
            return Content{};
        case Token::True:
        case Token::False:
        {
            auto res = this->deserialize_bool();
            _TRY(res);
            return Content::from_bool(res.unwrap_unchecked());
        }
        case Token::Number:
        {
            auto res = this->deserialize_num();
            _TRY(res);
            const auto text = res.unwrap_unchecked();
            if (const auto val = Int::from_str(text))
            {
                return Content::from_int(*val);
            }
            const auto val = flt::parse<f64>(text);
            if (!val)
            {
                return Error::InvalidNumber;
            }
            return Content::from_float(*val);
        }
        case Token::String:
        {
            auto res = this->deserialize_string();
            _TRY(res);
            return Content::from_string(res.unwrap_unchecked());
        }
        case Token::ArrayBegin:
        {
            auto seq_res = this->deserialize_seq();
            _TRY(seq_res);
            auto seq = seq_res.unwrap_unchecked();
            auto items = Vec<Content>{};
            _TRY(seq.for_each<Content>([&](Content val) { items.push(mem::move(val)); }));
            return Content::from_seq(mem::move(items));
        }
        case Token::ObjectBegin:
        {
            auto obj_res = this->deserialize_obj();
            _TRY(obj_res);
            auto obj = obj_res.unwrap_unchecked();
            auto entries = Vec<Content::Entry>{};
            _TRY(obj.for_each<Content>(
                [&](Str key, Content val) { entries.push({String::from(key), mem::move(val)}); }));
            return Content::from_map(mem::move(entries));
        }
        default:
            return Error::InvalidToken;
    }
}

auto Deserializer::deserialize_ignored() -> Result<IgnoredAny>
{
    _TRY(this->deserialize_content());
    return IgnoredAny{};
}

auto Deserializer::deserialize_char() -> Result<char32_t>
{
    auto res = this->deserialize_str();
    _TRY(res);
    const auto val = serde::single_char(res.unwrap_unchecked());
    if (!val)
    {
        return Error::InvalidString;
    }
    return char32_t(*val);
}

auto Deserializer::deserialize_string() -> Result<String>
{
    auto res = this->deserialize_str();
    _TRY(res);
    return String::from(res.unwrap_unchecked());
}

auto Deserializer::deserialize_unit() -> Result<>
{
    return this->deserialize_null();
}

Deserializer::DeserializeSeq::DeserializeSeq(Deserializer& inn) : m_des{inn} {}

auto Deserializer::DeserializeSeq::end() -> Result<>
{
    if (m_finished)
    {
        return Ok{};
    }

    _TRY(m_des.read_tok(Token::ArrayEnd));
    m_finished = true;
    return Ok{};
}

auto Deserializer::DeserializeSeq::next_imp() -> Result<bool>
{
    if (m_finished)
    {
        return false;
    }

    auto tok_res = m_des.peek_tok();
    _TRY(tok_res);
    if (const auto tok = tok_res.unwrap_unchecked(); tok == Token::ArrayEnd)
    {
        // The bracket is read here, not left for whoever reads on: an array inside of another one would
        // otherwise end the outer one with its own bracket.
        _TRY(m_des.read_tok(Token::ArrayEnd));
        m_finished = true;
        return false;
    }

    if (m_count != 0)
    {
        _TRY(m_des.read_tok(Token::Comma));
    }

    m_count += 1;

    return true;
}

Deserializer::DeserializeObj::DeserializeObj(Deserializer& inn) : m_des{inn} {}

auto Deserializer::DeserializeObj::end() -> Result<>
{
    if (m_finished)
    {
        return Ok{};
    }

    _TRY(m_des.read_tok(Token::ObjectEnd));
    m_finished = true;
    return Ok{};
}

auto Deserializer::DeserializeObj::next_imp() -> Result<bool>
{
    if (m_finished)
    {
        return false;
    }

    auto tok_res = m_des.peek_tok();
    _TRY(tok_res);
    if (const auto tok = tok_res.unwrap_unchecked(); tok == Token::ObjectEnd)
    {
        // read here for the same reason as the bracket of an array
        _TRY(m_des.read_tok(Token::ObjectEnd));
        m_finished = true;
        return false;
    }

    if (m_count != 0)
    {
        _TRY(m_des.read_tok(Token::Comma));
    }
    m_count += 1;
    return true;
}

auto Deserializer::DeserializeObj::next_name() -> Result<Option<String>>
{
    auto res = this->next_key();
    _TRY(res);
    const auto key = res.unwrap_unchecked();
    return key ? Option<String>{String::from(*key)} : Option<String>{};
}

auto Deserializer::DeserializeObj::next_key() -> Result<Option<Str>>
{
    auto has_next_res = this->next_imp();
    _TRY(has_next_res);
    if (const auto has_next = has_next_res.unwrap_unchecked(); !has_next)
    {
        return Option<Str>{};
    }

    auto key_res = m_des.deserialize_str();
    _TRY(key_res);
    const auto key = key_res.unwrap_unchecked();
    return Option<Str>{key};
}

}  // namespace ib::serde::json
