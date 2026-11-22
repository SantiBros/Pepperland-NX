// The game's script data formats (see hx_data.h).

#include "hx_data.h"

#include <zlib.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace hx {

bool IsArrayType(uint32_t type) {
  return type == kArray || type == kCommand || type == kProperty;
}

bool IsTextType(uint32_t type) {
  switch (type) {
    case kVar:
    case kFunc:
    case kObject:
    case kSymbol:
    case kIfdef:
    case kString:
    case kDefine:
    case kInclude:
    case kMerge:
    case kIfndef:
    case kUndef:
      return true;
    default:
      return false;
  }
}

Node Node::Int(int32_t v) {
  Node n;
  n.type = kInt;
  n.i = v;
  return n;
}

Node Node::Sym(std::string_view v) {
  Node n;
  n.type = kSymbol;
  n.s = std::string(v);
  return n;
}

Node Node::Arr(uint32_t type, std::vector<Node> items) {
  Node n;
  n.type = type;
  n.items = std::move(items);
  return n;
}

// --- encryption --------------------------------------------------------------------------------

namespace {
uint32_t NextKey(uint32_t key) {
  // Park-Miller "minimal standard" with Schrage's method, in 32-bit signed arithmetic.
  const int32_t seed = int32_t(key);
  const int32_t hi = seed / 0x1F31D;
  const int32_t lo = seed - hi * 0x1F31D;
  int64_t r = int64_t(lo) * 0x41A7 - int64_t(hi) * 0xB14;
  if (r <= 0) r += 0x7FFFFFFF;
  return uint32_t(r);
}

uint32_t LE32(const uint8_t* p) {
  return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}

void PutLE32(std::vector<uint8_t>& v, uint32_t x) {
  for (int i = 0; i < 4; ++i) v.push_back(uint8_t(x >> (8 * i)));
}

void SetLE32(std::vector<uint8_t>& v, size_t at, uint32_t x) {
  for (int i = 0; i < 4; ++i) v[at + i] = uint8_t(x >> (8 * i));
}
}  // namespace

uint32_t CryptKey(const uint8_t* data, size_t size) {
  return size >= 4 ? LE32(data) : 0;
}

std::vector<uint8_t> Decrypt(const uint8_t* data, size_t size) {
  std::vector<uint8_t> out;
  if (size < 4) return out;
  uint32_t key = LE32(data);
  out.resize(size - 4);
  for (size_t i = 0; i < out.size(); ++i) {
    key = NextKey(key);
    out[i] = data[4 + i] ^ uint8_t(key);
  }
  return out;
}

std::vector<uint8_t> Encrypt(const std::vector<uint8_t>& plain, uint32_t key) {
  std::vector<uint8_t> out;
  out.reserve(plain.size() + 4);
  PutLE32(out, key);
  uint32_t k = key;
  for (uint8_t b : plain) {
    k = NextKey(k);
    out.push_back(b ^ uint8_t(k));
  }
  return out;
}

// --- SHA-1 ------------------------------------------------------------------------------------

std::array<uint8_t, 20> Sha1(const uint8_t* data, size_t size) {
  uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
  auto rol = [](uint32_t x, int n) { return (x << n) | (x >> (32 - n)); };
  std::vector<uint8_t> m(data, data + size);
  const uint64_t bits = uint64_t(size) * 8;
  m.push_back(0x80);
  while (m.size() % 64 != 56) m.push_back(0);
  for (int i = 7; i >= 0; --i) m.push_back(uint8_t(bits >> (8 * i)));
  for (size_t block = 0; block < m.size(); block += 64) {
    uint32_t w[80];
    for (int i = 0; i < 16; ++i) {
      const uint8_t* p = &m[block + 4 * i];
      w[i] = uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
    }
    for (int i = 16; i < 80; ++i) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
    for (int i = 0; i < 80; ++i) {
      uint32_t f, k;
      if (i < 20) {
        f = (b & c) | (~b & d);
        k = 0x5A827999;
      } else if (i < 40) {
        f = b ^ c ^ d;
        k = 0x6ED9EBA1;
      } else if (i < 60) {
        f = (b & c) | (b & d) | (c & d);
        k = 0x8F1BBCDC;
      } else {
        f = b ^ c ^ d;
        k = 0xCA62C1D6;
      }
      const uint32_t t = rol(a, 5) + f + e + k + w[i];
      e = d;
      d = c;
      c = rol(b, 30);
      b = a;
      a = t;
    }
    h[0] += a;
    h[1] += b;
    h[2] += c;
    h[3] += d;
    h[4] += e;
  }
  std::array<uint8_t, 20> out;
  for (int i = 0; i < 5; ++i) {
    for (int j = 0; j < 4; ++j) out[4 * i + j] = uint8_t(h[i] >> (24 - 8 * j));
  }
  return out;
}

// --- .dtb --------------------------------------------------------------------------------------

namespace {
struct Reader {
  const std::vector<uint8_t>& d;
  size_t o = 0;
  bool ok = true;
  int depth = 0;
  bool Need(size_t n) {
    if (o + n > d.size()) ok = false;
    return ok;
  }
  uint32_t U32() {
    if (!Need(4)) return 0;
    const uint32_t v = LE32(&d[o]);
    o += 4;
    return v;
  }
  uint16_t U16() {
    if (!Need(2)) return 0;
    const uint16_t v = uint16_t(d[o] | d[o + 1] << 8);
    o += 2;
    return v;
  }
  bool ReadArray(Node* n) {
    if (++depth > 200) return ok = false;
    const uint16_t count = U16();
    n->line = U32();
    n->items.resize(count);
    for (uint16_t k = 0; k < count && ok; ++k) ReadNode(&n->items[k]);
    --depth;
    return ok;
  }
  void ReadNode(Node* n) {
    n->type = U32();
    if (!ok) return;
    if (IsArrayType(n->type)) {
      ReadArray(n);
    } else if (IsTextType(n->type)) {
      const uint32_t len = U32();
      if (!Need(len)) return;
      n->s.assign(reinterpret_cast<const char*>(&d[o]), len);
      o += len;
    } else if (n->type == kFloat) {
      const uint32_t bits = U32();
      std::memcpy(&n->f, &bits, 4);
    } else {
      n->i = int32_t(U32());
    }
  }
};

void WriteNode(std::vector<uint8_t>& out, const Node& n);

void WriteArray(std::vector<uint8_t>& out, const Node& n) {
  const uint16_t count = uint16_t(n.items.size());
  out.push_back(uint8_t(count));
  out.push_back(uint8_t(count >> 8));
  PutLE32(out, n.line);
  for (const Node& c : n.items) WriteNode(out, c);
}

void WriteNode(std::vector<uint8_t>& out, const Node& n) {
  PutLE32(out, n.type);
  if (IsArrayType(n.type)) {
    WriteArray(out, n);
  } else if (IsTextType(n.type)) {
    PutLE32(out, uint32_t(n.s.size()));
    out.insert(out.end(), n.s.begin(), n.s.end());
  } else if (n.type == kFloat) {
    uint32_t bits;
    std::memcpy(&bits, &n.f, 4);
    PutLE32(out, bits);
  } else {
    PutLE32(out, uint32_t(n.i));
  }
}
}  // namespace

bool ParseDtb(const std::vector<uint8_t>& plain, Node* root, std::string* error) {
  if (plain.empty() || plain[0] != 0x01) {
    if (error) *error = "not a .dtb (first byte)";
    return false;
  }
  Reader r{plain};
  r.o = 1;
  *root = Node();
  root->type = kArray;
  if (!r.ReadArray(root) || r.o != plain.size()) {
    if (error) *error = r.ok ? "trailing bytes" : "truncated";
    return false;
  }
  return true;
}

std::vector<uint8_t> WriteDtb(const Node& root) {
  std::vector<uint8_t> out{0x01};
  WriteArray(out, root);
  return out;
}

// --- text snippets -----------------------------------------------------------------------------

namespace {
struct TextParser {
  std::string_view t;
  size_t o = 0;
  uint32_t line;
  std::string err;

  void Skip() {
    while (o < t.size()) {
      const char c = t[o];
      if (c == '\n') {
        ++line;
        ++o;
      } else if (c == ' ' || c == '\t' || c == '\r') {
        ++o;
      } else if (c == ';') {
        while (o < t.size() && t[o] != '\n') ++o;
      } else {
        break;
      }
    }
  }
  static bool Delim(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '(' || c == ')' || c == '{' ||
           c == '}' || c == '[' || c == ']' || c == ';' || c == '"';
  }
  bool ParseItems(Node* arr, char close) {
    arr->line = line;
    for (;;) {
      Skip();
      if (o >= t.size()) {
        if (close) err = "missing " + std::string(1, close) + " (line " + std::to_string(arr->line) + ")";
        return !close;
      }
      const char c = t[o];
      if (c == close) {
        ++o;
        return true;
      }
      if (c == ')' || c == '}' || c == ']') {
        err = "unexpected " + std::string(1, c) + " at line " + std::to_string(line);
        return false;
      }
      Node n;
      if (!ParseNode(&n)) return false;
      arr->items.push_back(std::move(n));
    }
  }
  bool ParseNode(Node* n) {
    const char c = t[o];
    if (c == '(' || c == '{' || c == '[') {
      ++o;
      n->type = c == '(' ? kArray : c == '{' ? kCommand : kProperty;
      return ParseItems(n, c == '(' ? ')' : c == '{' ? '}' : ']');
    }
    if (c == '"') {
      ++o;
      n->type = kString;
      while (o < t.size() && t[o] != '"') {
        if (t[o] == '\\' && o + 1 < t.size()) {
          const char e = t[o + 1];
          n->s += e == 'q' ? '"' : e == 'n' ? '\n' : e;
          o += 2;
          continue;
        }
        if (t[o] == '\n') ++line;
        n->s += t[o++];
      }
      if (o >= t.size()) {
        err = "unterminated string";
        return false;
      }
      ++o;
      return true;
    }
    if (c == '\'') {
      ++o;
      n->type = kSymbol;
      while (o < t.size() && t[o] != '\'') n->s += t[o++];
      if (o >= t.size()) {
        err = "unterminated symbol";
        return false;
      }
      ++o;
      return true;
    }
    const size_t start = o;
    while (o < t.size() && !Delim(t[o])) ++o;
    const std::string word(t.substr(start, o - start));
    if (word[0] == '$' && word.size() > 1) {
      n->type = kVar;
      n->s = word.substr(1);
      return true;
    }
    if (word == "kDataEmpty") {
      n->type = kEmpty;
      return true;
    }
    char* end = nullptr;
    const long v = std::strtol(word.c_str(), &end, 10);
    if (end && *end == 0 && (std::isdigit(uint8_t(word[0])) || (word.size() > 1 && word[0] == '-'))) {
      n->type = kInt;
      n->i = int32_t(v);
      return true;
    }
    const float f = std::strtof(word.c_str(), &end);
    if (end && *end == 0 && word.find('.') != std::string::npos &&
        (std::isdigit(uint8_t(word[0])) || word[0] == '-' || word[0] == '.')) {
      n->type = kFloat;
      n->f = f;
      return true;
    }
    n->type = kSymbol;
    n->s = word;
    return true;
  }
};
}  // namespace

bool ParseDta(std::string_view text, Node* root, std::string* error, uint32_t first_line) {
  TextParser p{text, 0, first_line, {}};
  *root = Node();
  root->type = kArray;
  if (!p.ParseItems(root, 0)) {
    if (error) *error = p.err;
    return false;
  }
  return true;
}

std::string ToText(const Node& n) {
  if (IsArrayType(n.type)) {
    const char* br = n.type == kArray ? "()" : n.type == kCommand ? "{}" : "[]";
    std::string s(1, br[0]);
    for (size_t k = 0; k < n.items.size(); ++k) {
      if (k) s += ' ';
      s += ToText(n.items[k]);
    }
    return s + br[1];
  }
  switch (n.type) {
    case kInt:
      return std::to_string(n.i);
    case kFloat: {
      char b[32];
      std::snprintf(b, sizeof(b), "%g", double(n.f));
      return b;
    }
    case kVar:
      return "$" + n.s;
    case kString:
      return "\"" + n.s + "\"";
    case kSymbol: {
      bool plain = !n.s.empty();
      for (char c : n.s) plain = plain && (std::isalnum(uint8_t(c)) || c == '_' || c == '.' || c == '/');
      return plain ? n.s : "'" + n.s + "'";
    }
    case kEmpty:
      return "kDataEmpty";
    case kIfdef:
      return "#ifdef " + n.s;
    case kIfndef:
      return "#ifndef " + n.s;
    case kElse:
      return "#else";
    case kEndif:
      return "#endif";
    case kDefine:
      return "#define " + n.s;
    case kInclude:
      return "#include " + n.s;
    default:
      return IsTextType(n.type) ? n.s : "<" + std::to_string(n.type) + ">";
  }
}

// --- main_xbox.hdr -----------------------------------------------------------------------------

bool ArkHeader::Parse(const std::vector<uint8_t>& encrypted, std::string* error) {
  auto fail = [&](const char* what) {
    if (error) *error = what;
    return false;
  };
  if (encrypted.size() < 8) return fail("header too small");
  key = CryptKey(encrypted.data(), encrypted.size());
  plain = Decrypt(encrypted.data(), encrypted.size());
  Reader r{plain};
  version = r.U32();
  if (version != 5) return fail("archive header version is not 5");
  r.U32();  // archive count
  const uint32_t nsizes = r.U32();
  if (nsizes > 256) return fail("bad archive count");
  sizes.clear();
  sizes_at.clear();
  for (uint32_t k = 0; k < nsizes && r.ok; ++k) {
    sizes_at.push_back(r.o);
    sizes.push_back(r.U32());
  }
  const uint32_t npaths = r.U32();
  if (npaths > 256) return fail("bad path count");
  paths.clear();
  for (uint32_t k = 0; k < npaths && r.ok; ++k) {
    const uint32_t len = r.U32();
    if (!r.Need(len)) break;
    paths.emplace_back(reinterpret_cast<const char*>(&plain[r.o]), len);
    r.o += len;
  }
  const uint32_t table_size = r.U32();
  if (!r.Need(table_size)) return fail("truncated string table");
  const size_t table_at = r.o;
  r.o += table_size;
  const uint32_t noffs = r.U32();
  std::vector<uint32_t> offs;
  for (uint32_t k = 0; k < noffs && r.ok; ++k) offs.push_back(r.U32());
  auto str = [&](uint32_t index) -> std::string {
    if (index >= offs.size() || offs[index] >= table_size) return {};
    const char* p = reinterpret_cast<const char*>(&plain[table_at + offs[index]]);
    size_t n = 0;
    while (n < table_size - offs[index] && p[n]) ++n;
    return std::string(p, n);
  };
  const uint32_t nentries = r.U32();
  if (!r.ok || nentries > 1000000) return fail("bad entry count");
  entries.clear();
  entries.reserve(nentries);
  for (uint32_t k = 0; k < nentries && r.ok; ++k) {
    ArkEntry e;
    e.at = r.o;
    const uint32_t lo = r.U32();
    const uint32_t hi = r.U32();
    e.offset = uint64_t(hi) << 32 | lo;
    const uint32_t name = r.U32();
    const uint32_t dir = r.U32();
    e.size = r.U32();
    e.unpacked = r.U32();
    const std::string d = str(dir);
    e.path = (d.empty() || d == ".") ? str(name) : d + "/" + str(name);
    entries.push_back(std::move(e));
  }
  if (!r.ok) return fail("truncated entries");
  return true;
}

const ArkEntry* ArkHeader::Find(std::string_view path) const {
  for (const ArkEntry& e : entries) {
    if (e.path == path) return &e;
  }
  return nullptr;
}

void ArkHeader::SetEntry(const ArkEntry& entry, uint64_t offset, uint32_t size) {
  SetLE32(plain, entry.at, uint32_t(offset));
  SetLE32(plain, entry.at + 4, uint32_t(offset >> 32));
  SetLE32(plain, entry.at + 16, size);
  SetLE32(plain, entry.at + 20, 0);
  for (ArkEntry& e : entries) {
    if (e.at == entry.at) {
      e.offset = offset;
      e.size = size;
      e.unpacked = 0;
    }
  }
}

void ArkHeader::SetArchiveSize(size_t index, uint32_t size) {
  sizes[index] = size;
  SetLE32(plain, sizes_at[index], size);
}

uint64_t ArkHeader::ArchiveStart(size_t index) const {
  uint64_t a = 0;
  for (size_t k = 0; k < index && k < sizes.size(); ++k) a += sizes[k];
  return a;
}

std::vector<uint8_t> ArkHeader::Encrypted() const {
  return Encrypt(plain, key);
}

// Scene files.

namespace {

constexpr uint32_t kMiloMagic = 0xCBBEDEAF;

uint32_t ReadLe32(const uint8_t* p) {
  return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}

bool Inflate(const uint8_t* in, size_t size, size_t limit, std::vector<uint8_t>* out) {
  z_stream z{};
  if (inflateInit2(&z, -15) != Z_OK) return false;
  out->assign(limit + 1, 0);
  z.next_in = const_cast<Bytef*>(in);
  z.avail_in = uInt(size);
  z.next_out = out->data();
  z.avail_out = uInt(out->size());
  const int r = inflate(&z, Z_FINISH);
  const size_t produced = out->size() - z.avail_out;
  const bool whole = r == Z_STREAM_END && z.avail_in == 0 && produced <= limit;
  inflateEnd(&z);
  out->resize(produced);
  return whole;
}

bool Deflate(const uint8_t* in, size_t size, std::vector<uint8_t>* out) {
  z_stream z{};
  if (deflateInit2(&z, Z_BEST_COMPRESSION, Z_DEFLATED, -15, 8, Z_DEFAULT_STRATEGY) != Z_OK) {
    return false;
  }
  out->assign(deflateBound(&z, uLong(size)), 0);
  z.next_in = const_cast<Bytef*>(in);
  z.avail_in = uInt(size);
  z.next_out = out->data();
  z.avail_out = uInt(out->size());
  const int r = deflate(&z, Z_FINISH);
  out->resize(out->size() - z.avail_out);
  deflateEnd(&z);
  return r == Z_STREAM_END;
}

}  // namespace

bool Milo::Parse(const std::vector<uint8_t>& file, std::string* error) {
  if (file.size() < 16 || ReadLe32(file.data()) != kMiloMagic) {
    *error = "scene file: not a packed scene";
    return false;
  }
  const uint32_t header_size = ReadLe32(file.data() + 4);
  const uint32_t count = ReadLe32(file.data() + 8);
  const uint32_t largest = ReadLe32(file.data() + 12);
  if (count == 0 || count > 4096 || header_size < 16 + 4ull * count || header_size > file.size() ||
      largest == 0 || largest > (64u << 20)) {
    *error = "scene file: header";
    return false;
  }
  header.assign(file.begin(), file.begin() + header_size);
  stored.clear();
  unpacked.clear();
  data.clear();
  size_t at = header_size;
  for (uint32_t i = 0; i < count; ++i) {
    const uint32_t size = ReadLe32(file.data() + 16 + 4 * i);
    if (size > file.size() - at) {
      *error = "scene file: block size";
      return false;
    }
    std::vector<uint8_t> block;
    if (!Inflate(file.data() + at, size, largest, &block)) {
      *error = "scene file: block " + std::to_string(i) + " does not unpack";
      return false;
    }
    stored.emplace_back(file.begin() + at, file.begin() + at + size);
    unpacked.push_back(block.size());
    data.insert(data.end(), block.begin(), block.end());
    at += size;
  }
  if (at != file.size()) {
    *error = "scene file: bytes after the last block";
    return false;
  }
  return true;
}

bool Milo::Repack(std::vector<uint8_t>* out, std::string* error) const {
  *out = header;
  size_t at = 0;
  for (size_t i = 0; i < stored.size(); ++i) {
    std::vector<uint8_t> was;
    if (!Inflate(stored[i].data(), stored[i].size(), unpacked[i], &was) ||
        at + unpacked[i] > data.size()) {
      *error = "scene file: repack";
      return false;
    }
    const uint8_t* now = data.data() + at;
    std::vector<uint8_t> block;
    if (std::equal(was.begin(), was.end(), now)) {
      block = stored[i];
    } else if (!Deflate(now, unpacked[i], &block)) {
      *error = "scene file: pack failed";
      return false;
    }
    const uint32_t size = uint32_t(block.size());
    for (int b = 0; b < 4; ++b) (*out)[16 + 4 * i + b] = uint8_t(size >> (8 * b));
    out->insert(out->end(), block.begin(), block.end());
    at += unpacked[i];
  }
  if (at != data.size()) {
    *error = "scene file: size changed";
    return false;
  }
  return true;
}

}  // namespace hx
