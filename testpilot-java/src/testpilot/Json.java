package testpilot;

import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/** A minimal JSON parser. Numbers are returned as Double. */
public final class Json {
    private final String text;
    private int pos;

    private Json(String text) { this.text = text; }

    public static Object parse(String text) {
        Json parser = new Json(text);
        Object value = parser.value();
        parser.skipSpace();
        if (parser.pos < text.length()) throw parser.error("extra content");
        return value;
    }

    private Models.ValidationException error(String why) {
        return new Models.ValidationException(
                "Invalid JSON at position " + pos + ": " + why);
    }

    private void skipSpace() {
        while (pos < text.length() && " \t\r\n".indexOf(text.charAt(pos)) >= 0) {
            pos++;
        }
    }

    private boolean take(char expected) {
        skipSpace();
        if (pos < text.length() && text.charAt(pos) == expected) {
            pos++;
            return true;
        }
        return false;
    }

    private void require(char expected) {
        if (!take(expected)) throw error("expected '" + expected + "'");
    }

    private Object value() {
        skipSpace();
        if (take('{')) return object();
        if (take('[')) return array();
        if (take('"')) return string();
        if (literal("true")) return Boolean.TRUE;
        if (literal("false")) return Boolean.FALSE;
        if (literal("null")) return null;
        return number();
    }

    private boolean literal(String word) {
        if (!text.startsWith(word, pos)) return false;
        pos += word.length();
        return true;
    }

    private Map<String, Object> object() {
        Map<String, Object> map = new LinkedHashMap<>();
        if (take('}')) return map;
        do {
            require('"');
            String key = string();
            require(':');
            map.put(key, value());
        } while (take(','));
        require('}');
        return map;
    }

    private List<Object> array() {
        List<Object> items = new ArrayList<>();
        if (take(']')) return items;
        do {
            items.add(value());
        } while (take(','));
        require(']');
        return items;
    }

    private String string() {
        StringBuilder out = new StringBuilder();
        while (pos < text.length()) {
            char c = text.charAt(pos++);
            if (c == '"') return out.toString();
            if (c != '\\') {
                out.append(c);
                continue;
            }
            if (pos >= text.length()) break;
            char escape = text.charAt(pos++);
            switch (escape) {
                case 'n' -> out.append('\n');
                case 't' -> out.append('\t');
                case 'r' -> out.append('\r');
                case 'b' -> out.append('\b');
                case 'f' -> out.append('\f');
                case '"', '\\', '/' -> out.append(escape);
                case 'u' -> out.append(unicode());
                default -> throw error("bad escape");
            }
        }
        throw error("unterminated string");
    }

    private char unicode() {
        try {
            int code = Integer.parseInt(text.substring(pos, pos + 4), 16);
            pos += 4;
            return (char) code;
        } catch (RuntimeException e) {
            throw error("bad unicode escape");
        }
    }

    private Double number() {
        int start = pos;
        while (pos < text.length()
                && "+-.eE0123456789".indexOf(text.charAt(pos)) >= 0) {
            pos++;
        }
        try {
            return Double.valueOf(text.substring(start, pos));
        } catch (NumberFormatException e) {
            throw error("unexpected value");
        }
    }
}
