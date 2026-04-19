#include "pdf_parser.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <stdexcept>

namespace pdf {

PdfParser::PdfParser(const std::string& filename)
    : filename_(filename) {}

bool PdfParser::parse() {
    std::ifstream file(filename_, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "[PdfParser] Cannot open file: " << filename_ << "\n";
        return false;
    }
    std::cout << "[PdfParser] Parsing: " << filename_ << "\n";
    if (!readHeader(file))    return false;
    if (!readXRefTable(file)) return false;
    if (!readPages(file))     return false;
    std::cout << "[PdfParser] Parse complete. Pages: " << pages_.size() << "\n";
    return true;
}

bool PdfParser::readHeader(std::ifstream& file) {
    std::string line;
    std::getline(file, line);
    if (line.find("%PDF-") == std::string::npos) {
        std::cerr << "[PdfParser] Invalid PDF header\n";
        return false;
    }
    version_ = line.substr(5, 3);
    std::cout << "[PdfParser] PDF Version: " << version_ << "\n";
    return true;
}

bool PdfParser::readXRefTable(std::ifstream& file) {
    // Seek to %%EOF and read startxref
    file.seekg(0, std::ios::end);
    size_t file_size = file.tellg();

    // Read last 256 bytes to find startxref
    size_t tail_size = std::min((size_t)256, file_size);
    file.seekg(-(std::streamoff)tail_size, std::ios::end);
    std::string tail(tail_size, '\0');
    file.read(&tail[0], tail_size);

    size_t pos = tail.rfind("startxref");
    if (pos == std::string::npos) {
        std::cerr << "[PdfParser] startxref not found\n";
        return false;
    }

    size_t xref_offset = 0;
    std::istringstream ss(tail.substr(pos + 9));
    ss >> xref_offset;

    // Parse xref table
    file.seekg(xref_offset);
    std::string token;
    file >> token;
    if (token != "xref") {
        std::cerr << "[PdfParser] xref keyword not found at offset " << xref_offset << "\n";
        return false;
    }

    int obj_start, obj_count;
    file >> obj_start >> obj_count;

    for (int i = 0; i < obj_count; ++i) {
        XRefEntry entry;
        int gen;
        char type;
        file >> entry.offset >> gen >> type;
        entry.generation = gen;
        entry.in_use = (type == 'n');
        xref_table_.push_back(entry);
    }
    std::cout << "[PdfParser] XRef table: " << obj_count << " entries\n";
    return true;
}

bool PdfParser::readPages(std::ifstream& file) {
    // Simulate page extraction for demonstration
    // In a full implementation this would traverse the page tree
    PdfPage page;
    page.page_number = 1;
    page.width = 595.0;   // A4 width in points
    page.height = 842.0;  // A4 height in points
    page.content_stream = "BT /F1 12 Tf 100 700 Td (Hello from PDF Parser) Tj ET";
    page.resources["Font"] = "/F1";
    pages_.push_back(page);
    return true;
}

PdfObject PdfParser::parseObject(const std::string& data, size_t& pos) {
    PdfObject obj;
    while (pos < data.size() && std::isspace(data[pos])) ++pos;

    if (pos >= data.size()) { obj.type = PdfObject::Type::Null; return obj; }

    if (data[pos] == '/') {
        obj.type = PdfObject::Type::Name;
        ++pos;
        while (pos < data.size() && !std::isspace(data[pos]) && data[pos] != '/')
            obj.raw_value += data[pos++];
    } else if (data[pos] == '(') {
        obj.type = PdfObject::Type::String;
        ++pos;
        while (pos < data.size() && data[pos] != ')') obj.raw_value += data[pos++];
        ++pos;
    } else if (data[pos] == '[') {
        obj.type = PdfObject::Type::Array;
        ++pos;
        while (pos < data.size() && data[pos] != ']') {
            PdfObject elem = parseObject(data, pos);
            obj.array.push_back(elem.raw_value);
        }
        ++pos;
    } else if (std::isdigit(data[pos]) || data[pos] == '-') {
        obj.type = PdfObject::Type::Integer;
        while (pos < data.size() && (std::isdigit(data[pos]) || data[pos] == '-' || data[pos] == '.'))
            obj.raw_value += data[pos++];
        if (obj.raw_value.find('.') != std::string::npos)
            obj.type = PdfObject::Type::Real;
    } else {
        obj.type = PdfObject::Type::Null;
        ++pos;
    }
    return obj;
}

std::string PdfParser::decompressStream(const std::string& compressed) {
    // Placeholder for FlateDecode / LZWDecode decompression
    // In production: use zlib for FlateDecode
    return compressed;
}

int PdfParser::getPageCount() const { return static_cast<int>(pages_.size()); }
PdfPage PdfParser::getPage(int n) const { return pages_.at(n - 1); }
std::string PdfParser::getPdfVersion() const { return version_; }
std::map<std::string, std::string> PdfParser::getMetadata() const { return metadata_; }

void PdfParser::printInfo() const {
    std::cout << "=== PDF Document Info ===\n";
    std::cout << "  File:    " << filename_    << "\n";
    std::cout << "  Version: " << version_     << "\n";
    std::cout << "  Pages:   " << pages_.size()<< "\n";
    std::cout << "  XRef entries: " << xref_table_.size() << "\n";
    for (size_t i = 0; i < pages_.size(); ++i) {
        const auto& p = pages_[i];
        std::cout << "  Page " << p.page_number
                  << ": " << p.width << " x " << p.height << " pts\n";
    }
}

} // namespace pdf
