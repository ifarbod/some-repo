// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

//! The driver for the crates `json5` and `serde_json`, see ../../README.md

use std::fmt::{self, Write as _};
use std::hint::black_box;
use std::marker::PhantomData;
use std::time::Instant;

use serde::de::{IgnoredAny, MapAccess, SeqAccess, Visitor};
use serde::ser::{SerializeMap, SerializeSeq};
use serde::{Deserialize, Deserializer, Serialize, Serializer};
use serde_bytes::ByteBuf;

// MARK: the types, ../ib.cpp has the same ones

/// any value, with the order of the keys
enum Any {
    Null,
    Bool(bool),
    U64(u64),
    I64(i64),
    F64(f64),
    Str(String),
    Seq(Vec<Any>),
    Map(Vec<(String, Any)>),
}

impl<'de> Deserialize<'de> for Any {
    fn deserialize<D: Deserializer<'de>>(des: D) -> Result<Self, D::Error> {
        struct AnyVisitor;

        impl<'de> Visitor<'de> for AnyVisitor {
            type Value = Any;

            fn expecting(&self, f: &mut fmt::Formatter) -> fmt::Result {
                f.write_str("any value")
            }
            fn visit_unit<E>(self) -> Result<Any, E> {
                Ok(Any::Null)
            }
            fn visit_bool<E>(self, v: bool) -> Result<Any, E> {
                Ok(Any::Bool(v))
            }
            fn visit_u64<E>(self, v: u64) -> Result<Any, E> {
                Ok(Any::U64(v))
            }
            fn visit_i64<E>(self, v: i64) -> Result<Any, E> {
                Ok(Any::I64(v))
            }
            fn visit_f64<E>(self, v: f64) -> Result<Any, E> {
                Ok(Any::F64(v))
            }
            fn visit_str<E>(self, v: &str) -> Result<Any, E> {
                Ok(Any::Str(v.to_owned()))
            }
            fn visit_seq<A: SeqAccess<'de>>(self, mut seq: A) -> Result<Any, A::Error> {
                let mut res = Vec::new();
                while let Some(item) = seq.next_element()? {
                    res.push(item);
                }
                Ok(Any::Seq(res))
            }
            fn visit_map<A: MapAccess<'de>>(self, mut map: A) -> Result<Any, A::Error> {
                let mut res = Vec::new();
                while let Some(entry) = map.next_entry()? {
                    res.push(entry);
                }
                Ok(Any::Map(res))
            }
        }
        des.deserialize_any(AnyVisitor)
    }
}

impl Serialize for Any {
    fn serialize<S: Serializer>(&self, ser: S) -> Result<S::Ok, S::Error> {
        match self {
            Any::Null => ser.serialize_unit(),
            Any::Bool(v) => ser.serialize_bool(*v),
            Any::U64(v) => ser.serialize_u64(*v),
            Any::I64(v) => ser.serialize_i64(*v),
            Any::F64(v) => ser.serialize_f64(*v),
            Any::Str(v) => ser.serialize_str(v),
            Any::Seq(v) => {
                let mut seq = ser.serialize_seq(Some(v.len()))?;
                for item in v {
                    seq.serialize_element(item)?;
                }
                seq.end()
            }
            Any::Map(v) => {
                let mut map = ser.serialize_map(Some(v.len()))?;
                for (key, val) in v {
                    map.serialize_entry(key, val)?;
                }
                map.end()
            }
        }
    }
}

impl Any {
    /// what the text of the value does not say: integers and floats are different, and floats are exact
    fn dump(&self, out: &mut String) {
        match self {
            Any::Null => out.push('n'),
            Any::Bool(v) => write!(out, "{v}").unwrap(),
            Any::U64(v) => write!(out, "i{v}").unwrap(),
            Any::I64(v) => write!(out, "i{v}").unwrap(),
            Any::F64(v) => write!(out, "f{:x}", v.to_bits()).unwrap(),
            Any::Str(v) => json_str(out, v),
            Any::Seq(v) => {
                out.push('[');
                for item in v {
                    item.dump(out);
                    out.push(',');
                }
                out.push(']');
            }
            Any::Map(v) => {
                out.push('{');
                for (key, val) in v {
                    json_str(out, key);
                    out.push(':');
                    val.dump(out);
                    out.push(',');
                }
                out.push('}');
            }
        }
    }
}

/// a map with any keys, in their order
struct Pairs<K, V>(Vec<(K, V)>);

impl<'de, K: Deserialize<'de>, V: Deserialize<'de>> Deserialize<'de> for Pairs<K, V> {
    fn deserialize<D: Deserializer<'de>>(des: D) -> Result<Self, D::Error> {
        struct PairsVisitor<K, V>(PhantomData<(K, V)>);

        impl<'de, K: Deserialize<'de>, V: Deserialize<'de>> Visitor<'de> for PairsVisitor<K, V> {
            type Value = Pairs<K, V>;

            fn expecting(&self, f: &mut fmt::Formatter) -> fmt::Result {
                f.write_str("a map")
            }
            fn visit_map<A: MapAccess<'de>>(self, mut map: A) -> Result<Self::Value, A::Error> {
                let mut res = Vec::new();
                while let Some(entry) = map.next_entry()? {
                    res.push(entry);
                }
                Ok(Pairs(res))
            }
        }
        des.deserialize_map(PairsVisitor(PhantomData))
    }
}

impl<K: Serialize, V: Serialize> Serialize for Pairs<K, V> {
    fn serialize<S: Serializer>(&self, ser: S) -> Result<S::Ok, S::Error> {
        let mut map = ser.serialize_map(Some(self.0.len()))?;
        for (key, val) in &self.0 {
            map.serialize_entry(key, val)?;
        }
        map.end()
    }
}

#[derive(Serialize, Deserialize)]
enum Shape {
    W { a: i32, b: i32 },
    X(i32, i32),
    Y(i32),
    Z,
}

#[derive(Serialize, Deserialize)]
struct Config {
    name: String,
    count: i32,
    ratio: Option<f64>,
    items: Vec<Any>,
    shape: Option<Shape>,
    #[serde(default, rename = "a tag")]
    tag: char,
}

#[derive(Serialize, Deserialize)]
#[serde(deny_unknown_fields)]
struct Strict {
    a: u8,
    b: (bool, f32),
}

#[derive(Serialize, Deserialize)]
struct Row {
    id: i64,
    name: String,
    values: Vec<i64>,
    ratios: Vec<f64>,
}

#[derive(Serialize, Deserialize)]
struct Data {
    rows: Vec<Row>,
}

/// a type that has itself in it
#[derive(Default, Serialize, Deserialize)]
#[serde(default)]
struct Tree {
    next: Option<Box<Tree>>,
    items: Vec<Tree>,
}

// MARK: nested

/// parses and writes a value with a depth of `depth`, too much for the stack is a crash
fn nested(kind: &str, depth: usize) {
    let (open, val, close) = match kind {
        "seq" => ("[", "[]", "]"),
        "map" => ("{a:", "{}", "}"),
        "tree" => ("{next:", "{}", "}"),
        _ => ("{items:[", "{}", "]}"),
    };
    let text = open.repeat(depth) + val + &close.repeat(depth);
    let res = match kind {
        "seq" | "map" => json5::to_string(&json5::from_str::<Any>(&text).unwrap()),
        _ => json5::to_string(&json5::from_str::<Tree>(&text).unwrap()),
    };
    println!("{}", res.unwrap().len());
}

// MARK: diff

fn json_str(out: &mut String, text: &str) {
    out.push('"');
    for c in text.chars() {
        match c {
            '"' | '\\' => {
                out.push('\\');
                out.push(c);
            }
            c if (c as u32) < 0x20 || c as u32 == 0x7f => write!(out, "\\u{:04x}", c as u32).unwrap(),
            c => out.push(c),
        }
    }
    out.push('"');
}

/// the value as JSON5, or the error
fn show<'de, T: Deserialize<'de> + Serialize>(text: &'de str) -> String {
    match json5::from_str::<T>(text) {
        Ok(val) => match json5::to_string(&val) {
            Ok(res) => format!("ok: {res}"),
            Err(err) => format!("cannot be written: {err}"),
        },
        Err(err) => format!("error: {err}"),
    }
}

fn diff_one(out: &mut String, text: &str) {
    let mut dump = String::new();
    if let Ok(val) = json5::from_str::<Any>(text) {
        val.dump(&mut dump);
    }
    out.push_str("{\"dump\":");
    json_str(out, &dump);
    out.push_str(",\"ignored\":");
    json_str(out, &json5::from_str::<IgnoredAny>(text).map_or_else(|err| err.to_string(), |_| String::new()));

    macro_rules! types {
        ($($name:literal: $type:ty,)*) => {
            $(
                out.push_str(concat!(",\"", $name, "\":"));
                json_str(out, &show::<$type>(text));
            )*
        };
    }
    types! {
        "any": Any,
        "unit": (),
        "bool": bool,
        "i8": i8,
        "u8": u8,
        "i32": i32,
        "u32": u32,
        "i64": i64,
        "u64": u64,
        "i128": i128,
        "u128": u128,
        "f32": f32,
        "f64": f64,
        "char": char,
        "string": String,
        "str": &str,
        "bytes": ByteBuf,
        "option": Option<i32>,
        "option string": Option<String>,
        "seq": Vec<i32>,
        "seq float": Vec<f64>,
        "seq option": Vec<Option<bool>>,
        "seq shape": Vec<Shape>,
        "tuple": (i32, String),
        "array": [f64; 3],
        "seq tuple": Vec<(Any, Any)>,
        "shape": Shape,
        "config": Config,
        "strict": Strict,
        "map": Pairs<String, Any>,
        "map str": Pairs<&str, IgnoredUnit>,
        "map char": Pairs<char, i32>,
        "map bool": Pairs<bool, Any>,
        "map i8": Pairs<i8, Any>,
        "map u64": Pairs<u64, Any>,
        "map i128": Pairs<i128, Any>,
        "map f64": Pairs<f64, Any>,
        "map unit": Pairs<(), Any>,
        "map option": Pairs<Option<String>, Any>,
        "map option int": Pairs<Option<i32>, Any>,
        "map shape": Pairs<Shape, Any>,
        "map bytes": Pairs<ByteBuf, Any>,
        "map seq": Pairs<Vec<i32>, Any>,
        "map tuple": Pairs<(i32, i32), Any>,
        "map array": Pairs<[i32; 2], Any>,
        "map map": Pairs<Pairs<String, i32>, Any>,
        "map strict": Pairs<Strict, Any>,
    }
    out.push('}');
}

/// `IgnoredAny`, that can be written
struct IgnoredUnit;

impl<'de> Deserialize<'de> for IgnoredUnit {
    fn deserialize<D: Deserializer<'de>>(des: D) -> Result<Self, D::Error> {
        IgnoredAny::deserialize(des).map(|_| IgnoredUnit)
    }
}

impl Serialize for IgnoredUnit {
    fn serialize<S: Serializer>(&self, ser: S) -> Result<S::Ok, S::Error> {
        ser.serialize_unit()
    }
}

/// one line of JSON for every document
fn diff(input: &[u8]) {
    let mut pos = 0;
    let mut out = String::new();
    while pos < input.len() {
        let len = u32::from_le_bytes(input[pos..pos + 4].try_into().unwrap()) as usize;
        let bytes = &input[pos + 4..pos + 4 + len];
        pos += 4 + len;
        match std::str::from_utf8(bytes) {
            Ok(text) => diff_one(&mut out, text),
            Err(_) => out.push_str("{}"),
        }
        out.push('\n');
    }
    use std::io::Write as _;
    std::io::stdout().write_all(out.as_bytes()).unwrap();
}

/// one line for every 8 bytes: what `f32` and `f64` with these bits are written as
fn floats(input: &[u8]) {
    let mut out = String::new();
    for bytes in input.chunks_exact(8) {
        let bits = u64::from_le_bytes(bytes.try_into().unwrap());
        let wide = json5::to_string(&f64::from_bits(bits)).unwrap();
        let narrow = json5::to_string(&f32::from_bits(bits as u32)).unwrap();
        writeln!(out, "{wide} {narrow}").unwrap();
    }
    print!("{out}");
}

/// one line for every scalar value: the classes that it is in, how it is escaped, and how it is in an error
fn chars() {
    use json5::char::{escape, is_json5_identifier, is_json5_identifier_start, is_json5_line_terminator, is_json5_whitespace};
    let mut out = String::new();
    for c in '\0'..=char::MAX {
        let classes = [is_json5_whitespace(c), is_json5_line_terminator(c), is_json5_identifier_start(c), is_json5_identifier(c)];
        for class in classes {
            out.push(if class { '1' } else { '0' });
        }
        let debug = format!("{:?}", c.to_string());
        writeln!(out, " {} {} {debug}", escape('"', c).unwrap_or(""), escape('\'', c).unwrap_or("")).unwrap();
    }
    print!("{out}");
}

// MARK: bench

/// the median of the batches, in nanoseconds
fn measure<T>(mut f: impl FnMut() -> T) -> f64 {
    let mut batch = 1u64;
    loop {
        let start = Instant::now();
        for _ in 0..batch {
            black_box(f());
        }
        if start.elapsed().as_millis() >= 10 {
            break;
        }
        batch *= 2;
    }
    let mut times: Vec<f64> = (0..11)
        .map(|_| {
            let start = Instant::now();
            for _ in 0..batch {
                black_box(f());
            }
            start.elapsed().as_nanos() as f64 / batch as f64
        })
        .collect();
    times.sort_by(f64::total_cmp);
    times[5]
}

fn bench_json5(op: &str, text: &str) -> Option<f64> {
    Some(match op {
        "parse" => measure(|| json5::from_str::<Any>(black_box(text)).unwrap()),
        "skip" => measure(|| json5::from_str::<IgnoredAny>(black_box(text)).unwrap()),
        "serialize" => {
            let val: Any = json5::from_str(text).unwrap();
            measure(|| json5::to_string(black_box(&val)).unwrap())
        }
        "de" => measure(|| json5::from_str::<Data>(black_box(text)).unwrap()),
        "ser" => {
            let val: Data = json5::from_str(text).unwrap();
            measure(|| json5::to_string(black_box(&val)).unwrap())
        }
        _ => return None,
    })
}

/// none if the document is not JSON
fn bench_serde_json(op: &str, text: &str) -> Option<f64> {
    let any: Any = serde_json::from_str(text).ok()?;
    Some(match op {
        "parse" => measure(|| serde_json::from_str::<Any>(black_box(text)).unwrap()),
        "skip" => measure(|| serde_json::from_str::<IgnoredAny>(black_box(text)).unwrap()),
        "serialize" => measure(|| serde_json::to_string_pretty(black_box(&any)).unwrap()),
        "de" => measure(|| serde_json::from_str::<Data>(black_box(text)).unwrap()),
        "ser" => {
            let val: Data = serde_json::from_str(text).unwrap();
            measure(|| serde_json::to_string_pretty(black_box(&val)).unwrap())
        }
        _ => return None,
    })
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    match args[1].as_str() {
        "diff" => return diff(&std::fs::read(&args[2]).unwrap()),
        "floats" => return floats(&std::fs::read(&args[2]).unwrap()),
        "chars" => return chars(),
        "nested" => return nested(&args[2], args[3].parse().unwrap()),
        _ => {}
    }
    let text = std::fs::read_to_string(&args[3]).unwrap();
    let res = match args[1].as_str() {
        "bench" => bench_json5(&args[2], &text),
        _ => bench_serde_json(&args[2], &text),
    };
    match res {
        Some(ns) => println!("{ns}"),
        None => println!("none"),
    }
}
