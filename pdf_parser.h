#pragma once
#include <string>
#include <map>
#include <vector>
#include <memory>

namespace pdf {

struct PdfObject {
    enum class Type { Integer, Real, String, Name, Array, Dictionary, Stream, Null, Boolean };
    Type type;
    std::string raw_value;
    std::map<std::string, std::string> dict;
    std::vector<std::string> array;
    std::string stream_data;
};

struct XRefEntry {
    size_t offset;
    int generation;
    bool in_use;
};

struct PdfPage {
    int page_number;
    double width;
    double height;
    std::string content_stream;
    std::map<std::string, std::string> resources;
};

class PdfParser {
public:
    explicit PdfParser(const std::string& filename);
    ~PdfParser() = default;

    bool parse();
    int getPageCount() const;
    PdfPage getPage(int page_number) const;
    std::string getPdfVersion() const;
    std::map<std::string, std::string> getMetadata() const;

    void printInfo() const;

private:
    std::string filename_;
    std::string version_;
    std::vector<XRefEntry> xref_table_;
    std::vector<PdfPage> pages_;
    std::map<std::string, std::string> metadata_;

    bool readHeader(std::ifstream& file);
    bool readXRefTable(std::ifstream& file);
    bool readPages(std::ifstream& file);
    PdfObject parseObject(const std::string& data, size_t& pos);
    std::string decompressStream(const std::string& compressed);
    void extractMetadata(const std::string& info_dict);
};

} // namespace pdf
