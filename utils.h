#pragma once
#include <array>
#include <assert.h>
#include <cstdint>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <string.h>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using std::mutex;
using std::string;
using std::string_view;
using std::unique_ptr;
using std::unordered_map;
using std::unordered_set;
using std::vector;
using namespace std::string_view_literals;
using std::array;
using std::exception;
using std::function;
using i8 = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;

using f16 = _Float16;
using f32 = float;
using f64 = double;

class DeferObject {
    function<void()> defered;

  public:
    inline DeferObject(function<void()> to_run) { defered = to_run; }
    inline void defuse() {
        this->defered = []() {};
    }
    inline ~DeferObject() { (defered)(); }
};

#define BRIDGET_MERGE_IDENTIFIERS(a, b) a##b
#define BRIDGET_MAKE_UNIQUE_LABEL(a)                                           \
    BRIDGET_MERGE_IDENTIFIERS(_bridget_unique_name_, a)
#define BRIDGET_MAKE_UNIQUE_IDENTIFIER BRIDGET_MAKE_UNIQUE_LABEL(__LINE__)

#define DEFER(expr)                                                            \
    DeferObject BRIDGET_MAKE_UNIQUE_IDENTIFIER {                               \
        [&]() {                                                                \
            expr;                                                              \
            return;                                                            \
        }                                                                      \
    }

template <typename T> class SharedValue {
    struct SharedValueInner {
        T m_value;
        mutex m_lock;
    };
    std::shared_ptr<SharedValueInner> m_ptr;

  public:
    SharedValue(T &&value) {
        m_ptr = std::make_shared<SharedValueInner>();
        m_ptr->m_value = std::move(value);
    }

    T get() {
        m_ptr->m_lock.lock();
        T out = m_ptr->m_value;
        m_ptr->m_lock.unlock();
        return out;
    }

    void set(T &&value) {
        m_ptr->m_lock.lock();
        m_ptr->m_value = std::move(value);
        m_ptr->m_lock.unlock();
    }

    template <typename U> U with(function<U(T &)> to_run) {
        if constexpr (std::is_void<U>()) {
            m_ptr->m_lock.lock();
            try {
                to_run(m_ptr->m_value);
            } catch (exception E) {
                m_ptr->m_lock.unlock();
                throw E;
            };
            m_ptr->m_lock.unlock();
            return;
        } else {
            m_ptr->m_lock.lock();
            U out;
            try {
                out = to_run(m_ptr->m_value);
            } catch (exception E) {
                m_ptr->m_lock.unlock();
                throw E;
            };
            m_ptr->m_lock.unlock();
            return out;
        }
    }
};

template <typename T> struct DefaultHasher {
    size_t operator()(const T &v) const {
        uint8_t *bytes = (uint8_t *)(&v);
        size_t count = sizeof(T);
        size_t out = 0;
        for (size_t i = 0; i < count; i++) {
            out ^= std::hash<uint8_t>{}(bytes[i]);
        }
        return out;
    }
};

template <typename T, typename HASHER>
bool set_contains(const unordered_set<T, HASHER> &set, const T &value) {
    auto it = set.find(value);
    return it != set.end();
}
template <typename T, typename U, typename HASHER>
bool map_contains(const unordered_map<T, U, HASHER> &map, const T &value) {
    auto it = map.find(value);
    return it != map.end();
}

class Any {
  public:
    inline virtual ~Any() {}
    inline virtual const char *get_type_name() const {
        return "UNDEFINED TYPE NAME";
    };
    template <typename T> bool is_type() const {
        return dynamic_cast<const T *>(this) != nullptr;
    }
    template <typename T> const T *cast_to() const {
        return dynamic_cast<const T *>(this);
    }
    template <typename T> T *cast_to() { return dynamic_cast<T *>(this); }
};

template <typename T> struct AnyBox : public Any {
    T value;
    AnyBox() {};
    AnyBox(T &&in_value) { value = std::move(in_value); }
    AnyBox(const T &in_value) { value = in_value; }
    virtual const char *get_type_name() const { return typeid(T).name(); }
};

template <typename T>
T clamp(const T &value, const T &min_value, const T &max_value) {
    if (value < min_value) {
        return min_value;
    } else if (value > max_value) {
        return max_value;
    } else {
        return value;
    }
}

template <typename... Args>
string string_format(const char *fmt, Args... args) {
    int count = snprintf(nullptr, 0, fmt, args...);
    string out;
    out.reserve(count + 1);
    for (int i = 0; i < count + 1; i++) {
        out.push_back(' ');
    }
    snprintf(&out[0], count + 1, fmt, args...);
    return out;
};
template <typename T> unique_ptr<T> new_object(T &&value) {
    return unique_ptr<T>(new T(std::move(value)));
}
template <typename T> unique_ptr<T> new_object(const T &value) {
    return unique_ptr<T>(new T(std::move(value)));
}

#ifndef BRIDGET_NO_UI
#include <raylib.h>
struct Bounds {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    bool check_collision_point(int x, int y) const;
    bool check_collision_bounds(Bounds b) const;
};

struct WidgetStyle {
    Color text_color = BLACK;
    Color background_color = GRAY;
    Color border_color = BLACK;
    int text_height = 20;
    int header_text_height = 26;
    int text_padding = 2;
    int icon_width = 40;
};

class UI;
class Widget {
  public:
    UI *ui;
    bool is_header;
    Bounds bounds;
    WidgetStyle style;
    virtual ~Widget();
    virtual void on_update();
    virtual void on_render();
    virtual void on_created();
    virtual void update_bounds_from_text(string_view txt);
    virtual void update_bounds_from_texture(Texture *texture);
    virtual void render_text_lines(string_view txt);
    virtual void render_text_lines_retrieve(string_view txt, int &out_x,
                                            int &out_y);
    virtual void render_texture(Texture *texture, Color tint);
};

struct UIBUilderState {
    int start_x = 0;
    int start_y = 0;
    int width = 0;
    int height = 0;
    int offset = 0;
    int starting_offset = 0;
    bool vertical = true;
    int max_height = 10;
    bool is_scrollbox = false;
    string data_name;
};

struct ScrollBoxData {
    int scroll_amount;
    int previous_height;
};

struct TextInputData {
    string content = "";
    bool was_selected = false;
    float blink_timer = 0.;
};

class UI {
    UIBUilderState m_current_state;
    vector<UIBUilderState> m_previous_states;
    vector<unique_ptr<Widget>> m_widgets;
    unordered_map<string, unique_ptr<Any>> m_data;
    unordered_map<string, ScrollBoxData> m_scroll_box_data;
    unordered_map<string, TextInputData> m_text_input_data;
    WidgetStyle m_style;
    int m_padding = 2;

  public:
    UI();
    void ui_update_offset(Bounds b);
    Bounds ui_start_location();
    bool are_bounds_visible(Bounds b) const;
    Widget *create_new_widget(unique_ptr<Widget> &&widget);
    void begin_panel(int x, int y, int width);
    void end_panel();
    void begin_panel_horizontal(int x, int y, int width);
    void end_panel_horizontal();
    bool text_button(string_view content);
    void text(string_view content);
    void update();
    void draw();
    void begin_frame();
    void end_frame();
    void begin_scrollbox(int x, int y, int width, int height, string_view name);
    void end_scrollbox();
    bool text_input(string &output, int height, bool clear_input_on_enter,
                    string_view name, int width = -1);
    bool icon_button(Texture *texture);
    void icon(Texture *texture);
};

struct TextButton : public Widget {
  public:
    string text;

  public:
    virtual void on_update();
    virtual void on_render();
    virtual void on_created();
};

struct Text : public Widget {
  public:
    string text;
    WidgetStyle style;

  public:
    virtual void on_update();
    virtual void on_render();
    virtual void on_created();
};
struct IconButton : public Widget {
  public:
    Texture *texture_to_draw;

  public:
    virtual void on_update();
    virtual void on_render();
    virtual void on_created();
};

struct Icon : public Widget {
  public:
    Texture *texture_to_draw;

  public:
    virtual void on_update();
    virtual void on_render();
    virtual void on_created();
};

vector<string> split_text(string_view txt, int width, int text_height);

struct BeginScissoring : public Widget {
    Bounds bounds;
    bool draw_bounds = false;
    BeginScissoring(Bounds b, bool should_draw_bounds = false);
    BeginScissoring();
    virtual void on_render();
};

struct EndScissoring : public Widget {
    virtual void on_render();
};

struct TextInput : public Widget {
  public:
    string text;
    WidgetStyle style;
    bool selected;
    bool blink_on;

  public:
    virtual void on_update();
    virtual void on_render();
    virtual void on_created();
};

#ifdef BRIDGET_UI_IMPL

void UI::begin_panel(int x, int y, int width) {
    Bounds b = ui_start_location();
    b.x += x;
    b.y += y;
    b.width = width;
    m_previous_states.push_back(m_current_state);
    m_current_state = UIBUilderState{b.x, b.y, b.width, 0, true};
}

void UI::end_panel() {
    UIBUilderState prev_state = m_current_state;
    assert(m_previous_states.size() > 0);
    m_current_state = m_previous_states[m_previous_states.size() - 1];
    m_previous_states.pop_back();
    ui_update_offset({prev_state.start_x, prev_state.start_y, prev_state.width,
                      prev_state.offset});
}

void UI::begin_panel_horizontal(int x, int y, int width) {
    Bounds b = ui_start_location();
    b.x += x;
    b.y += y;
    b.width = width;
    m_previous_states.push_back(m_current_state);
    m_current_state = UIBUilderState{b.x, b.y, b.width, 0, .vertical = false};
}

void UI::end_panel_horizontal() {
    UIBUilderState prev_state = m_current_state;
    assert(m_previous_states.size() > 0);
    m_current_state = m_previous_states[m_previous_states.size() - 1];
    m_previous_states.pop_back();
    ui_update_offset({prev_state.start_x, prev_state.start_y, prev_state.offset,
                      prev_state.max_height});
}

Bounds UI::ui_start_location() {
    Bounds out;
    out.width = m_current_state.width;
    out.height = 0;
    if (m_current_state.vertical) {
        out.x = m_current_state.start_x + m_padding;
        out.y = m_current_state.start_y + m_padding + m_current_state.offset;
    } else {
        out.x = m_current_state.start_x + m_padding + m_current_state.offset;
        out.y = m_current_state.start_y + m_padding;
    }
    return out;
}

UI::UI() {}

Widget *UI::create_new_widget(unique_ptr<Widget> &&widget) {
    Bounds b = ui_start_location();
    widget->bounds = b;
    widget->ui = this;
    widget->style = this->m_style;
    widget->on_created();
    ui_update_offset(widget->bounds);
    Widget *out = widget.get();
    this->m_widgets.push_back(std::move(widget));
    return out;
}

bool UI::text_button(string_view content) {
    TextButton b;
    b.text = content;
    b.style = m_style;
    Widget *tmp = this->create_new_widget(std::make_unique<TextButton>(b));
    Bounds bounds = tmp->bounds;
    int m_x = GetMouseX();
    int m_y = GetMouseY();
    bool hit = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    bool col = (m_x >= bounds.x && m_x <= bounds.width + bounds.x &&
                m_y >= bounds.y && m_y <= bounds.height + bounds.y);
    return hit && col && are_bounds_visible(bounds);
}

void UI::text(string_view content) {
    Text b;
    b.text = content;
    b.style = m_style;
    this->create_new_widget(new_object<Text>(b));
}

void UI::update() {
    for (auto &i : m_widgets) {
        i->on_update();
    }
}

void UI::draw() {
    for (auto &i : m_widgets) {
        i->on_render();
    }
}

void TextButton::on_update() {}

void TextButton::on_created() { update_bounds_from_text(this->text); }

void TextButton::on_render() {
    DrawRectangle(bounds.x, bounds.y, bounds.width, bounds.height,
                  style.background_color);
    DrawRectangleLines(bounds.x, bounds.y, bounds.width, bounds.height,
                       style.background_color);
    render_text_lines(this->text);
}

void Text::on_update() {}

void Text::on_created() { update_bounds_from_text(this->text); }

void Text::on_render() { render_text_lines(this->text); }

void UI::begin_frame() {
    m_current_state = UIBUilderState{};
    m_previous_states.clear();
    m_widgets.clear();
}

void UI::end_frame() {}
Widget::~Widget() {}
void Widget::on_update() {}
void Widget::on_render() {}
void Widget::on_created() {}

void Widget::update_bounds_from_text(string_view txt) {
    int text_height =
        (is_header ? this->style.header_text_height : this->style.text_height);
    string st = string(txt);
    int w = MeasureText(st.c_str(), text_height);
    if (w <= bounds.width - this->style.text_padding * 2) {
        bounds.width = w + this->style.text_padding * 2;
        bounds.height = text_height + this->style.text_padding * 2;
    } else {
        string current = "";
        int dh = 0;
        for (char i : txt) {
            string old = current;
            current.push_back(i);
            int dw = MeasureText(current.c_str(), text_height);
            if (dw > bounds.width - this->style.text_padding * 2) {
                dh += 1;
                current = "";
                current.push_back(i);
            }
        }
        if (dh == 0) {
            dh = 1;
        }
        bounds.height = (dh * text_height) + this->style.text_padding * 2;
    }
}

vector<string> split_text(string_view txt, int width, int text_height) {
    string st = string(txt);
    int w = MeasureText(st.c_str(), text_height);
    if (w < width) {
        return {st};
    } else {
        string current = "";
        int dh = 0;
        vector<string> out;
        for (char i : txt) {
            string old = current;
            current.push_back(i);
            int dw = MeasureText(current.c_str(), text_height);
            if (dw > width) {
                dh += 1;
                out.push_back(old);
                current = "";
                current.push_back(i);
            }
        }
        if (current != "") {
            out.push_back(current);
        }
        return out;
    }
}

void Widget::render_text_lines_retrieve(string_view txt, int &out_x,
                                        int &out_y) {
    int text_height =
        (is_header ? this->style.header_text_height : this->style.text_height);
    if (text_height == 0) {
        return;
    }
    vector<string> lines =
        split_text(txt, bounds.width - style.text_padding * 2, text_height);
    int dh = 0;
    if (text_height * lines.size() >= bounds.height) {
        dh =
            (bounds.height - (int)(text_height * lines.size())) / (text_height);
    }
    for (const string &i : lines) {
        DrawText(i.c_str(), bounds.x + style.text_padding,
                 bounds.y + (dh)*text_height + style.text_padding, text_height,
                 style.text_color);
        dh += 1;
    }
    out_x = bounds.x + style.text_padding;
    if (dh == 0) {
        dh = 1;
    }
    out_y = (bounds.y + (dh - 1) * text_height + style.text_padding);
    if (lines.size() > 0) {
        out_x = bounds.x + style.text_padding +
                MeasureText(lines[lines.size() - 1].c_str(), text_height);
    }
}

void Widget::render_text_lines(string_view txt) {
    int x, y;
    render_text_lines_retrieve(txt, x, y);
}

void BeginScissoring::on_render() {
    if (draw_bounds) {
        DrawRectangleLines(bounds.x, bounds.y, bounds.width, bounds.height,
                           BLACK);
    }
    BeginScissorMode(bounds.x, bounds.y, bounds.width, bounds.height);
}

void EndScissoring::on_render() { EndScissorMode(); }

void UI::begin_scrollbox(int x, int y, int width, int height,
                         string_view name) {
    Bounds b = ui_start_location();
    b.x += x;
    b.y += y;
    b.width = width;
    b.height = height;
    m_previous_states.push_back(m_current_state);
    m_current_state = UIBUilderState{b.x, b.y, b.width, b.height, true};
    m_current_state.height = b.height;
    m_current_state.is_scrollbox = true;
    string nm = string(name);
    m_current_state.data_name = nm;
    if (map_contains(m_scroll_box_data, nm)) {
        ScrollBoxData dt = m_scroll_box_data[nm];
        m_current_state.offset = dt.scroll_amount;
        m_current_state.starting_offset = m_current_state.offset;
    } else {
        m_scroll_box_data[nm] = {};
        m_current_state.offset = 0;
        m_current_state.starting_offset = 0;
    }
    m_current_state.height = height;
    m_widgets.push_back(new_object<BeginScissoring>(BeginScissoring(b, true)));
}

void UI::end_scrollbox() {
    UIBUilderState data = m_current_state;
    assert(data.is_scrollbox);
    int total_height = data.offset - data.starting_offset;
    ScrollBoxData &dt = m_scroll_box_data[data.data_name];
    dt.previous_height = total_height;
    {
        if (are_bounds_visible(
                Bounds{data.start_x, data.start_y, data.width, data.height})) {
            if (Bounds{data.start_x, data.start_y, data.width, data.height}
                    .check_collision_point(GetMouseX(), GetMouseY())) {
                dt.scroll_amount += GetMouseWheelMove();
            }
        }
    }
    dt.scroll_amount = clamp(dt.scroll_amount, (-dt.previous_height), 0);
    UIBUilderState prev_state = m_current_state;
    assert(m_previous_states.size() > 0);
    m_current_state = m_previous_states[m_previous_states.size() - 1];
    m_previous_states.pop_back();
    ui_update_offset({prev_state.start_x, prev_state.start_y, prev_state.width,
                      prev_state.height});
    m_widgets.push_back(new_object(EndScissoring()));
}

bool Bounds::check_collision_bounds(Bounds b) const {
    Rectangle a_r;
    Rectangle b_r;
    a_r.x = (float)x;
    a_r.y = (float)y;
    a_r.width = (float)width;
    a_r.height = (float)height;
    b_r.x = (float)b.x;
    b_r.y = (float)b.y;
    b_r.width = (float)b.width;
    b_r.height = (float)b.height;
    return CheckCollisionRecs(a_r, b_r);
}

bool Bounds::check_collision_point(int x, int y) const {
    Rectangle a_r;
    a_r.x = (float)x;
    a_r.y = (float)y;
    a_r.width = (float)width;
    a_r.height = (float)height;
    return CheckCollisionPointRec(Vector2{(float)x, (float)y}, a_r);
}

bool UI::are_bounds_visible(Bounds b) const {
    return b.check_collision_bounds(
               Bounds{m_current_state.start_x, m_current_state.start_y,
                      m_current_state.width, m_current_state.height}) ||
           m_current_state.height == 0;
}

BeginScissoring::BeginScissoring() {}

BeginScissoring::BeginScissoring(Bounds b, bool should_draw_bounds) {
    bounds = b;
    draw_bounds = should_draw_bounds;
}

void TextInput::on_update() {}

void TextInput::on_created() {}

void TextInput::on_render() {
    DrawRectangleLines(bounds.x, bounds.y, bounds.width, bounds.height, BLACK);
    int x;
    int y;
    BeginScissorMode(bounds.x, bounds.y, bounds.width, bounds.height);
    render_text_lines_retrieve(this->text, x, y);
    if (this->selected && this->blink_on) {
        DrawRectangle(x, y, 1, this->style.text_height, this->style.text_color);
    }
    EndScissorMode();
}

bool UI::text_input(string &output, int height, bool clear_input_on_enter,
                    string_view name, int width) {
    TextInputData data;
    if (map_contains(m_text_input_data, string(name))) {
        data = m_text_input_data[string(name)];
    }
    Bounds b = ui_start_location();
    b.x += 2;
    b.y += 2;
    b.height = height;
    if (width != -1) {
        b.width = width;
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        data.was_selected = b.check_collision_point(GetMouseX(), GetMouseY());
    }
    bool should_return = false;
    if (data.was_selected) {
        while (true) {
            char c = GetCharPressed();
            if (c == 0) {
                break;
            }
            data.content.push_back(c);
        }
        if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
            if (data.content.size() > 0) {
                data.content.pop_back();
            }
        }
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressedRepeat(KEY_ENTER)) {
            should_return = true;
            output = data.content;
            if (clear_input_on_enter) {
                data.content.clear();
            }
        }
    }
    TextInput inp;
    inp.bounds = b;
    inp.style = this->m_style;
    inp.text = data.content;
    inp.selected = data.was_selected;
    inp.ui = this;
    inp.is_header = false;
    inp.blink_on = data.blink_timer > 0.4;
    data.blink_timer += GetFrameTime();
    if (data.blink_timer > 0.8) {
        data.blink_timer = 0.;
    }
    m_text_input_data[string(name)] = data;
    unique_ptr<Widget> widget = new_object<TextInput>(inp);
    ui_update_offset(widget->bounds);
    this->m_widgets.push_back(std::move(widget));
    return should_return;
}

void UI::ui_update_offset(Bounds bounds) {
    int max_x = bounds.width + bounds.x;
    int max_y = bounds.height + bounds.y;
    if (this->m_previous_states.size() > 0) {
        int dy = max_y - m_current_state.start_y;
        int dx = max_x - m_current_state.start_x;
        if (this->m_current_state.vertical) {
            this->m_current_state.offset = dy + m_padding * 2;
        } else {
            this->m_current_state.offset = dx + m_padding * 2;
        }
        if (dy > m_current_state.max_height) {
            m_current_state.max_height = dy;
        }
    }
}

bool UI::icon_button(Texture *texture) {
    IconButton b;
    b.texture_to_draw = texture;
    b.style = m_style;
    Widget *tmp = this->create_new_widget(new_object<IconButton>(b));
    Bounds bounds = tmp->bounds;
    int m_x = GetMouseX();
    int m_y = GetMouseY();
    bool hit = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    bool col = (m_x >= bounds.x && m_x <= bounds.width + bounds.x &&
                m_y >= bounds.y && m_y <= bounds.height + bounds.y);
    return hit && col && are_bounds_visible(bounds);
}

void UI::icon(Texture *texture) {
    Icon b;
    b.texture_to_draw = texture;
    b.style = m_style;
    this->create_new_widget(new_object<Icon>(b));
}

void IconButton::on_update() {}

void IconButton::on_created() {
    update_bounds_from_texture(this->texture_to_draw);
}

void IconButton::on_render() {
    DrawRectangleLines(bounds.x, bounds.y, bounds.width, bounds.height,
                       style.background_color);
    render_texture(texture_to_draw, WHITE);
}

void Icon::on_update() {}

void Icon::on_created() { update_bounds_from_texture(this->texture_to_draw); }

void Icon::on_render() { render_texture(texture_to_draw, WHITE); }

void Widget::update_bounds_from_texture(Texture *texture) {
    bounds.width = style.icon_width;
    bounds.height =
        ((float)texture->height / (float)texture->width) * (float)bounds.width;
}

void Widget::render_texture(Texture *texture, Color tint) {
    Rectangle source = {0, 0, (float)texture->width, (float)texture->height};
    Rectangle dest = {(float)bounds.x, (float)bounds.y, (float)bounds.width,
                      (float)bounds.height};
    DrawTexturePro(*texture, source, dest, {}, 0, tint);
}
#endif
#endif