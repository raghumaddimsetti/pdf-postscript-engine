#include "postscript_renderer.h"
#include <sstream>
#include <iostream>
#include <cmath>
#include <stdexcept>
#include <fstream>

namespace ps {

PostScriptRenderer::PostScriptRenderer(int width, int height)
    : width_(width), height_(height) {
    initOperators();
}

void PostScriptRenderer::initOperators() {
    operators_["moveto"]       = [this]{ op_moveto(); };
    operators_["lineto"]       = [this]{ op_lineto(); };
    operators_["curveto"]      = [this]{ op_curveto(); };
    operators_["closepath"]    = [this]{ op_closepath(); };
    operators_["fill"]         = [this]{ op_fill(); };
    operators_["stroke"]       = [this]{ op_stroke(); };
    operators_["setrgbcolor"]  = [this]{ op_setrgbcolor(); };
    operators_["setlinewidth"] = [this]{ op_setlinewidth(); };
    operators_["show"]         = [this]{ op_showtext(); };
    operators_["selectfont"]   = [this]{ op_selectfont(); };
    operators_["gsave"]        = [this]{ op_gsave(); };
    operators_["grestore"]     = [this]{ op_grestore(); };
    operators_["translate"]    = [this]{ op_translate(); };
    operators_["scale"]        = [this]{ op_scale(); };
    operators_["rotate"]       = [this]{ op_rotate(); };
}

bool PostScriptRenderer::loadScript(const std::string& ps_code) {
    std::cout << "[PS Renderer] Loading PostScript program (" 
              << ps_code.size() << " bytes)\n";
    auto tokens = tokenize(ps_code);
    std::cout << "[PS Renderer] Tokenized: " << tokens.size() << " tokens\n";
    for (const auto& tok : tokens) execute(tok);
    return true;
}

std::vector<std::string> PostScriptRenderer::tokenize(const std::string& code) {
    std::vector<std::string> tokens;
    std::istringstream ss(code);
    std::string tok;
    bool in_string = false;
    std::string str_buf;

    for (char ch : code) {
        if (ch == '(' && !in_string) {
            in_string = true;
            str_buf.clear();
        } else if (ch == ')' && in_string) {
            in_string = false;
            tokens.push_back("(" + str_buf + ")");
        } else if (in_string) {
            str_buf += ch;
        } else if (std::isspace(ch)) {
            if (!tok.empty()) { tokens.push_back(tok); tok.clear(); }
        } else if (ch == '%') {
            // Comment — skip until end of line
            break;
        } else {
            tok += ch;
        }
    }
    if (!tok.empty()) tokens.push_back(tok);
    return tokens;
}

void PostScriptRenderer::execute(const std::string& token) {
    // Check if token is a number
    bool is_number = false;
    try {
        size_t idx;
        std::stod(token, &idx);
        is_number = (idx == token.size());
    } catch (...) {}

    if (is_number) {
        operand_stack_.push_back(token);
        return;
    }

    // String literal
    if (!token.empty() && token.front() == '(') {
        operand_stack_.push_back(token.substr(1, token.size() - 2));
        return;
    }

    // Name literal
    if (!token.empty() && token.front() == '/') {
        operand_stack_.push_back(token);
        return;
    }

    // Operator lookup
    auto it = operators_.find(token);
    if (it != operators_.end()) {
        it->second();
    } else {
        // Unknown token — push as name
        operand_stack_.push_back(token);
    }
}

// ── Operator implementations ──────────────────────────────────────────────────

void PostScriptRenderer::op_moveto() {
    double y = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    double x = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    current_state_.current_point = {x, y};
    current_state_.path.clear();
    current_state_.path.push_back({x, y});
    RenderCommand cmd; cmd.op = RenderCommand::Op::MoveTo;
    cmd.args = {x, y}; commands_.push_back(cmd);
}

void PostScriptRenderer::op_lineto() {
    double y = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    double x = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    current_state_.path.push_back({x, y});
    current_state_.current_point = {x, y};
    RenderCommand cmd; cmd.op = RenderCommand::Op::LineTo;
    cmd.args = {x, y}; commands_.push_back(cmd);
}

void PostScriptRenderer::op_curveto() {
    double y3 = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    double x3 = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    double y2 = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    double x2 = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    double y1 = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    double x1 = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    // Approximate Bezier with line segments
    for (int i = 1; i <= 10; ++i) {
        double t = i / 10.0;
        double t2 = t * t, t3 = t2 * t;
        double mt = 1 - t, mt2 = mt * mt, mt3 = mt2 * mt;
        double px = mt3 * current_state_.current_point.x + 3*mt2*t*x1 + 3*mt*t2*x2 + t3*x3;
        double py = mt3 * current_state_.current_point.y + 3*mt2*t*y1 + 3*mt*t2*y2 + t3*y3;
        current_state_.path.push_back({px, py});
    }
    current_state_.current_point = {x3, y3};
    RenderCommand cmd; cmd.op = RenderCommand::Op::CurveTo;
    cmd.args = {x1,y1,x2,y2,x3,y3}; commands_.push_back(cmd);
}

void PostScriptRenderer::op_closepath() {
    if (!current_state_.path.empty())
        current_state_.path.push_back(current_state_.path.front());
    RenderCommand cmd; cmd.op = RenderCommand::Op::ClosePath; commands_.push_back(cmd);
}

void PostScriptRenderer::op_fill() {
    rasterizePath(current_state_.path, true);
    current_state_.path.clear();
    RenderCommand cmd; cmd.op = RenderCommand::Op::Fill; commands_.push_back(cmd);
}

void PostScriptRenderer::op_stroke() {
    rasterizePath(current_state_.path, false);
    current_state_.path.clear();
    RenderCommand cmd; cmd.op = RenderCommand::Op::Stroke; commands_.push_back(cmd);
}

void PostScriptRenderer::op_setrgbcolor() {
    double b = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    double g = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    double r = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    current_state_.current_color = {r, g, b, 1.0};
    RenderCommand cmd; cmd.op = RenderCommand::Op::SetColor;
    cmd.args = {r, g, b}; commands_.push_back(cmd);
}

void PostScriptRenderer::op_setlinewidth() {
    double w = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    current_state_.line_width = w;
    RenderCommand cmd; cmd.op = RenderCommand::Op::SetLineWidth;
    cmd.args = {w}; commands_.push_back(cmd);
}

void PostScriptRenderer::op_showtext() {
    std::string text = operand_stack_.back(); operand_stack_.pop_back();
    drawText(text, current_state_.current_point);
    RenderCommand cmd; cmd.op = RenderCommand::Op::ShowText;
    cmd.str_arg = text; commands_.push_back(cmd);
}

void PostScriptRenderer::op_selectfont() {
    double size = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    std::string name = operand_stack_.back(); operand_stack_.pop_back();
    if (!name.empty() && name.front() == '/') name = name.substr(1);
    current_state_.font_name = name;
    current_state_.font_size = size;
    RenderCommand cmd; cmd.op = RenderCommand::Op::SetFont;
    cmd.str_arg = name; cmd.args = {size}; commands_.push_back(cmd);
}

void PostScriptRenderer::op_gsave() {
    gstate_stack_.push(current_state_);
    RenderCommand cmd; cmd.op = RenderCommand::Op::Save; commands_.push_back(cmd);
}

void PostScriptRenderer::op_grestore() {
    if (!gstate_stack_.empty()) {
        current_state_ = gstate_stack_.top();
        gstate_stack_.pop();
    }
    RenderCommand cmd; cmd.op = RenderCommand::Op::Restore; commands_.push_back(cmd);
}

void PostScriptRenderer::op_translate() {
    double ty = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    double tx = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    current_state_.ctm.e += tx;
    current_state_.ctm.f += ty;
    RenderCommand cmd; cmd.op = RenderCommand::Op::Translate;
    cmd.args = {tx, ty}; commands_.push_back(cmd);
}

void PostScriptRenderer::op_scale() {
    double sy = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    double sx = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    current_state_.ctm.a *= sx;
    current_state_.ctm.d *= sy;
    RenderCommand cmd; cmd.op = RenderCommand::Op::Scale;
    cmd.args = {sx, sy}; commands_.push_back(cmd);
}

void PostScriptRenderer::op_rotate() {
    double angle_deg = std::stod(operand_stack_.back()); operand_stack_.pop_back();
    double rad = angle_deg * M_PI / 180.0;
    double cos_a = std::cos(rad), sin_a = std::sin(rad);
    Matrix& m = current_state_.ctm;
    Matrix new_m = {
        m.a*cos_a + m.c*sin_a,  m.b*cos_a + m.d*sin_a,
        -m.a*sin_a + m.c*cos_a, -m.b*sin_a + m.d*cos_a,
        m.e, m.f
    };
    m = new_m;
    RenderCommand cmd; cmd.op = RenderCommand::Op::Rotate;
    cmd.args = {angle_deg}; commands_.push_back(cmd);
}

void PostScriptRenderer::rasterizePath(const std::vector<Point>& path, bool fill) {
    if (path.empty()) return;
    std::cout << "[PS Renderer] Rasterizing path (" << path.size()
              << " pts, " << (fill ? "fill" : "stroke") << ")\n";
}

void PostScriptRenderer::drawText(const std::string& text, const Point& pos) {
    std::cout << "[PS Renderer] Draw text \"" << text
              << "\" at (" << pos.x << ", " << pos.y << ")"
              << " font=" << current_state_.font_name
              << " size=" << current_state_.font_size << "\n";
}

bool PostScriptRenderer::render() {
    std::cout << "[PS Renderer] Rendering " << commands_.size() << " commands "
              << "(" << width_ << "x" << height_ << " px)\n";
    return true;
}

bool PostScriptRenderer::saveOutput(const std::string& filename) {
    std::ofstream f(filename);
    if (!f) return false;
    f << "% PostScript render output log\n";
    f << "% Commands executed: " << commands_.size() << "\n";
    f << "% Canvas: " << width_ << " x " << height_ << "\n";
    std::cout << "[PS Renderer] Output saved: " << filename << "\n";
    return true;
}

void PostScriptRenderer::setPageSize(int w, int h) { width_ = w; height_ = h; }

} // namespace ps
