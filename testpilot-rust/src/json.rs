//! A minimal JSON parser.
use std::collections::BTreeMap;
use std::fmt;

#[derive(Debug, Clone, PartialEq)]
pub enum Json {
    Null,
    Bool(bool),
    Num(f64),
    Str(String),
    Arr(Vec<Json>),
    Obj(BTreeMap<String, Json>),
}

impl Json {
    pub fn as_str(&self) -> Option<&str> {
        match self {
            Json::Str(s) => Some(s),
            _ => None,
        }
    }

    pub fn get(&self, key: &str) -> Option<&Json> {
        match self {
            Json::Obj(map) => map.get(key),
            _ => None,
        }
    }
}

impl fmt::Display for Json {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Json::Null => write!(f, "null"),
            Json::Bool(b) => write!(f, "{b}"),
            Json::Num(n) => write!(f, "{n}"),
            Json::Str(s) => write!(f, "{s}"),
            Json::Arr(items) => write!(f, "[{} items]", items.len()),
            Json::Obj(map) => write!(f, "{{{} keys}}", map.len()),
        }
    }
}

struct Parser<'a> {
    chars: std::iter::Peekable<std::str::Chars<'a>>,
}

pub fn parse(text: &str) -> Result<Json, String> {
    let mut parser = Parser { chars: text.chars().peekable() };
    let value = parser.value(0)?;
    parser.skip_space();
    match parser.chars.next() {
        None => Ok(value),
        Some(_) => Err("invalid JSON: extra content".into()),
    }
}

impl Parser<'_> {
    fn skip_space(&mut self) {
        while self.chars.next_if(|c| c.is_whitespace()).is_some() {}
    }

    fn take(&mut self, expected: char) -> bool {
        self.skip_space();
        self.chars.next_if_eq(&expected).is_some()
    }

    fn require(&mut self, expected: char) -> Result<(), String> {
        if self.take(expected) {
            Ok(())
        } else {
            Err(format!("invalid JSON: expected '{expected}'"))
        }
    }

    fn value(&mut self, depth: usize) -> Result<Json, String> {
        if depth > 100 {
            return Err("invalid JSON: nesting too deep".into());
        }
        if self.take('{') {
            return self.object(depth + 1);
        }
        if self.take('[') {
            return self.array(depth + 1);
        }
        if self.take('"') {
            return Ok(Json::Str(self.string()?));
        }
        let mut word = String::new();
        while let Some(c) = self
            .chars
            .next_if(|c| c.is_ascii_alphanumeric() || "+-.".contains(*c))
        {
            word.push(c);
        }
        match word.as_str() {
            "true" => Ok(Json::Bool(true)),
            "false" => Ok(Json::Bool(false)),
            "null" => Ok(Json::Null),
            _ => word
                .parse()
                .map(Json::Num)
                .map_err(|_| format!("invalid JSON value: '{word}'")),
        }
    }

    fn object(&mut self, depth: usize) -> Result<Json, String> {
        let mut map = BTreeMap::new();
        if self.take('}') {
            return Ok(Json::Obj(map));
        }
        loop {
            self.require('"')?;
            let key = self.string()?;
            self.require(':')?;
            map.insert(key, self.value(depth)?);
            if !self.take(',') {
                break;
            }
        }
        self.require('}')?;
        Ok(Json::Obj(map))
    }

    fn array(&mut self, depth: usize) -> Result<Json, String> {
        let mut items = Vec::new();
        if self.take(']') {
            return Ok(Json::Arr(items));
        }
        loop {
            items.push(self.value(depth)?);
            if !self.take(',') {
                break;
            }
        }
        self.require(']')?;
        Ok(Json::Arr(items))
    }

    fn string(&mut self) -> Result<String, String> {
        let mut out = String::new();
        while let Some(c) = self.chars.next() {
            match c {
                '"' => return Ok(out),
                '\\' => out.push(match self.chars.next() {
                    Some('n') => '\n',
                    Some('t') => '\t',
                    Some(e @ ('"' | '\\' | '/')) => e,
                    _ => return Err("invalid JSON: unsupported escape".into()),
                }),
                _ => out.push(c),
            }
        }
        Err("invalid JSON: unterminated string".into())
    }
}
