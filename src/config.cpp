#include "config.h"
#include <fstream>
#include <sstream>

static bool read_file(const std::string& path, std::string& out, std::string& err)
{
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) { err = "Unable to open config file: " + path; return false; }
    std::ostringstream ss;
    ss << ifs.rdbuf();
    out = ss.str();
    return true;
}

// Extremely small JSON reader limited to the sample structure:
// { "targets": [ {"name":"...","browser":"...","args":"..."}, ... ],
//   "rules": [ {"pattern":"...","target":"..."}, ... ] }
static void parse_array_objects(const std::string& text, const std::string& key,
                                std::vector<std::string>& objects)
{
    // Find key
    size_t pos = text.find("\"" + key + "\"");
    if (pos == std::string::npos) return;
    pos = text.find('[', pos);
    if (pos == std::string::npos) return;
    // Extract bracketed array content
    int depth = 0;
    size_t start = pos;
    for (size_t i = pos; i < text.size(); ++i) {
        char c = text[i];
        if (c == '[') { if (depth++ == 0) start = i + 1; }
        else if (c == ']') { if (--depth == 0) { pos = i; break; } }
    }
    std::string arr = text.substr(start, pos - start);
    // Split on top-level commas between objects
    depth = 0; size_t last = 0;
    for (size_t i = 0; i <= arr.size(); ++i) {
        char c = (i < arr.size()) ? arr[i] : ','; // flush at end
        if (c == '{') depth++;
        else if (c == '}') depth--;
        else if (c == ',' && depth == 0) {
            std::string obj = arr.substr(last, i - last);
            // Trim whitespace
            size_t s = obj.find_first_not_of(" \t\r\n");
            size_t e = obj.find_last_not_of(" \t\r\n");
            if (s != std::string::npos) obj = obj.substr(s, e - s + 1);
            if (!obj.empty()) objects.push_back(obj);
            last = i + 1;
        }
    }
}

static std::string extract_string_field(const std::string& obj, const std::string& key)
{
    std::string needle = "\"" + key + "\"";
    size_t k = obj.find(needle);
    if (k == std::string::npos) return "";
    k = obj.find(':', k);
    if (k == std::string::npos) return "";
    // find opening quote for value
    size_t open = obj.find('"', k);
    if (open == std::string::npos) return "";
    // scan to closing unescaped quote
    size_t i = open + 1;
    for (; i < obj.size(); ++i) {
        if (obj[i] == '"') {
            // count backslashes immediately before this quote
            size_t bs = 0;
            size_t j = i;
            while (j > open + 1 && obj[--j] == '\\') bs++;
            if ((bs % 2) == 0) {
                break; // unescaped quote
            }
        }
    }
    if (i >= obj.size()) return "";
    std::string raw = obj.substr(open + 1, i - (open + 1));
    // unescape simple sequences: \" -> ", \\ -> \\, \n -> newline, etc.
    std::string out;
    out.reserve(raw.size());
    for (size_t p = 0; p < raw.size(); ++p) {
        if (raw[p] == '\\' && p + 1 < raw.size()) {
            char nxt = raw[p+1];
            switch (nxt) {
                case '"': out.push_back('"'); p++; break;
                case '\\': out.push_back('\\'); p++; break;
                case '/': out.push_back('/'); p++; break;
                case 'b': out.push_back('\b'); p++; break;
                case 'f': out.push_back('\f'); p++; break;
                case 'n': out.push_back('\n'); p++; break;
                case 'r': out.push_back('\r'); p++; break;
                case 't': out.push_back('\t'); p++; break;
                case 'u':
                    // ignore unicode escapes for simplicity: skip \uXXXX
                    if (p + 5 < raw.size()) {
                        p += 5; // skip uXXXX
                    } else {
                        p = raw.size();
                    }
                    break;
                default:
                    out.push_back(nxt);
                    p++;
                    break;
            }
        } else {
            out.push_back(raw[p]);
        }
    }
    return out;
}

std::optional<Config> load_config(const std::string &path, std::string &err)
{
    std::string text;
    if (!read_file(path, text, err)) return std::nullopt;

    Config cfg;
    std::vector<std::string> targetObjs;
    std::vector<std::string> ruleObjs;
    parse_array_objects(text, "targets", targetObjs);
    parse_array_objects(text, "rules", ruleObjs);

    for (const auto& t : targetObjs) {
        TargetConfig tc;
        tc.name = extract_string_field(t, "name");
        tc.browser = extract_string_field(t, "browser");
        tc.args = extract_string_field(t, "args");
        if (!tc.name.empty()) cfg.targets.push_back(std::move(tc));
    }
    for (const auto& r : ruleObjs) {
        RuleConfig rc;
        rc.pattern = extract_string_field(r, "pattern");
        rc.target = extract_string_field(r, "target");
        if (!rc.pattern.empty()) cfg.rules.push_back(std::move(rc));
    }

    return cfg;
}
