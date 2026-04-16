#include <poppler/cpp/poppler-document.h>
#include <poppler/cpp/poppler-page.h>
#include <poppler/cpp/poppler-rectangle.h>
#include <vector>
#include <string>
#include <nlohmann/json.hpp>

struct TextBlock {
    std::string text;
    double x1, y1, x2, y2;
};

class PdfParser {
public:
    static std::vector<TextBlock> parse(const std::string& path) {
        auto doc = poppler::document::load_from_file(path);
        if (!doc) return {};

        std::vector<TextBlock> blocks;
        for (int i = 0; i < doc->pages(); ++i) {
            auto page = doc->create_page(i);
            // text_list() provides individual text boxes with coordinates
            auto text_boxes = page->text_list(); 
            for (const auto& box : text_boxes) {
                auto rect = box.bbox();
                blocks.push_back({box.text().to_utf8(), rect.left(), rect.top(), rect.right(), rect.bottom()});
            }
        }
        return blocks;
    }
};
