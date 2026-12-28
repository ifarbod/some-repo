// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

//! The driver for `toml` and `toml_edit`, see ../../README.md

use std::fmt::Write as _;
use std::hint::black_box;
use std::time::Instant;

use serde::{Deserialize, Serialize};
use toml_edit::DocumentMut;

#[derive(Serialize, Deserialize)]
struct Row {
    id: i64,
    at: toml::value::Datetime,
    values: Vec<i64>,
    ratios: Vec<f64>,
}

#[derive(Serialize, Deserialize)]
struct Data {
    rows: Vec<Row>,
}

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

fn scalar(out: &mut String, kind: &str, text: &str) {
    write!(out, "[\"{kind}\",").unwrap();
    json_str(out, text);
    out.push(']');
}

fn tagged(out: &mut String, val: &toml::Value) {
    match val {
        toml::Value::String(x) => scalar(out, "string", x),
        toml::Value::Integer(x) => scalar(out, "integer", &x.to_string()),
        toml::Value::Float(x) => scalar(out, "float", &format!("{x:?}")),
        toml::Value::Boolean(x) => scalar(out, "bool", &x.to_string()),
        toml::Value::Datetime(x) => scalar(out, "datetime", &x.to_string()),
        toml::Value::Array(x) => {
            out.push_str("[\"array\"");
            for item in x {
                out.push(',');
                tagged(out, item);
            }
            out.push(']');
        }
        toml::Value::Table(x) => tagged_table(out, x),
    }
}

fn tagged_table(out: &mut String, table: &toml::Table) {
    out.push('{');
    for (i, (key, val)) in table.iter().enumerate() {
        if i != 0 {
            out.push(',');
        }
        json_str(out, key);
        out.push(':');
        tagged(out, val);
    }
    out.push('}');
}

/// one line of JSON for every document
fn diff(input: &[u8]) {
    let mut pos = 0;
    let mut out = String::new();
    while pos < input.len() {
        let len = u32::from_le_bytes(input[pos..pos + 4].try_into().unwrap()) as usize;
        let bytes = &input[pos + 4..pos + 4 + len];
        pos += 4 + len;
        let Ok(text) = std::str::from_utf8(bytes) else {
            out.push_str("{\"ok\":false}\n");
            continue;
        };
        match toml::from_str::<toml::Table>(text) {
            Ok(table) => {
                out.push_str("{\"ok\":true,\"value\":");
                tagged_table(&mut out, &table);
                out.push_str(",\"text\":");
                json_str(&mut out, &toml::to_string(&table).unwrap());
                out.push_str(",\"pretty\":");
                json_str(&mut out, &toml::to_string_pretty(&table).unwrap());
            }
            Err(err) => {
                out.push_str("{\"ok\":false,\"error\":");
                json_str(&mut out, &err.to_string());
            }
        }
        match text.parse::<DocumentMut>() {
            Ok(doc) => {
                out.push_str(",\"edit_ok\":true,\"edit\":");
                json_str(&mut out, &doc.to_string());
            }
            Err(err) => {
                out.push_str(",\"edit_ok\":false,\"edit\":");
                json_str(&mut out, &err.to_string());
            }
        }
        out.push_str("}\n");
    }
    use std::io::Write as _;
    std::io::stdout().write_all(out.as_bytes()).unwrap();
}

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

fn bench(op: &str, text: &str) -> Option<f64> {
    Some(match op {
        "parse" => measure(|| toml::from_str::<toml::Table>(black_box(text)).unwrap()),
        "serialize" => {
            let val: toml::Table = toml::from_str(text).unwrap();
            measure(|| toml::to_string(black_box(&val)).unwrap())
        }
        "de" => measure(|| toml::from_str::<Data>(black_box(text)).unwrap()),
        "ser" => {
            let val: Data = toml::from_str(text).unwrap();
            measure(|| toml::to_string(black_box(&val)).unwrap())
        }
        "access" => {
            let val: toml::Table = toml::from_str(text).unwrap();
            measure(|| black_box(&val)["dependencies"]["crate-3"]["limits"]["high"].as_integer().unwrap())
        }
        "edit_parse" => measure(|| black_box(text).parse::<DocumentMut>().unwrap()),
        "edit_format" => {
            let doc: DocumentMut = text.parse().unwrap();
            measure(|| black_box(&doc).to_string())
        }
        "edit_key" => {
            let mut doc: DocumentMut = text.parse().unwrap();
            let mut i = 0;
            measure(|| {
                i += 1;
                doc["package"]["edition"] = toml_edit::value(i);
                doc.to_string()
            })
        }
        _ => return None,
    })
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    match args[1].as_str() {
        "diff" => diff(&std::fs::read(&args[2]).unwrap()),
        _ => match bench(&args[2], &std::fs::read_to_string(&args[3]).unwrap()) {
            Some(ns) => println!("{ns}"),
            None => println!("none"),
        },
    }
}
