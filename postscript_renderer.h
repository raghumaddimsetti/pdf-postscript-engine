#pragma once
#include <string>
#include <stack>
#include <vector>
#include <map>
#include <functional>

namespace ps {

struct Point { double x, y; };
struct Color { double r, g, b, a = 1.0; };
struct Matrix { double a, b, c, d, e, f; };

struct GraphicsState {
    Color current_color;
    double line_width = 1.0;
    double font_size = 12.0;
    std::string font_name = "Helvetica";
    Matrix ctm = {1, 0, 0, 1, 0, 0}; // current transformation matrix
    Point current_point = {0, 0};
    std::vector<Point> path;
};

struct RenderCommand {
    enum class Op {
        MoveTo, LineTo, CurveTo, ClosePath,
        Fill, Stroke, Clip,
        SetColor, SetLineWidth,
        ShowText, SetFont,
        Save, Restore,
        Translate, Scale, Rotate
    };
    Op op;
    std::vector<double> args;
    std::string str_arg;
};

class PostScriptRenderer {
public:
    PostScriptRenderer(int width, int height);
    ~PostScriptRenderer() = default;

    bool loadScript(const std::string& ps_code);
    bool render();
    bool saveOutput(const std::string& filename);

    void setPageSize(int width, int height);
    std::vector<RenderCommand> getCommands() const { return commands_; }

private:
    int width_, height_;
    std::vector<RenderCommand> commands_;
    std::stack<GraphicsState> gstate_stack_;
    GraphicsState current_state_;
    std::vector<std::string> operand_stack_;

    // Operator handlers
    std::map<std::string, std::function<void()>> operators_;

    void initOperators();
    void execute(const std::string& token);
    std::vector<std::string> tokenize(const std::string& code);

    // Graphics operators
    void op_moveto();
    void op_lineto();
    void op_curveto();
    void op_closepath();
    void op_fill();
    void op_stroke();
    void op_setrgbcolor();
    void op_setlinewidth();
    void op_showtext();
    void op_selectfont();
    void op_gsave();
    void op_grestore();
    void op_translate();
    void op_scale();
    void op_rotate();

    void rasterizePath(const std::vector<Point>& path, bool fill);
    void drawText(const std::string& text, const Point& pos);
};

} // namespace ps
