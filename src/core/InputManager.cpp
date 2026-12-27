#include "core/InputManager.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace elymon {
namespace {

InputBinding Key(int code) { return {InputBinding::Device::Keyboard, code}; }
InputBinding Mouse(int code) { return {InputBinding::Device::Mouse, code}; }

}  // namespace

InputManager::InputManager() { ResetDefaults(); }

void InputManager::ResetDefaults() {
    SetBindings(Action::MoveUp, {Key(KEY_W)});
    SetBindings(Action::MoveLeft, {Key(KEY_A)});
    SetBindings(Action::MoveDown, {Key(KEY_S)});
    SetBindings(Action::MoveRight, {Key(KEY_D)});
    SetBindings(Action::UseTool, {Mouse(MOUSE_BUTTON_LEFT)});
    SetBindings(Action::CommandPet, {Mouse(MOUSE_BUTTON_RIGHT)});
    SetBindings(Action::PetSkill1, {Key(KEY_Q)});
    SetBindings(Action::PetSkill2, {Key(KEY_E)});
    SetBindings(Action::PetSkill3, {Key(KEY_F)});
    SetBindings(Action::PetUltimate, {Key(KEY_R)});
    SetBindings(Action::RecallPet, {Key(KEY_SPACE)});
    SetBindings(Action::Sprint, {Key(KEY_LEFT_SHIFT), Key(KEY_RIGHT_SHIFT)});
    SetBindings(Action::SelectSword, {Key(KEY_ONE)});
    SetBindings(Action::SelectAxe, {Key(KEY_TWO)});
    SetBindings(Action::SelectPickaxe, {Key(KEY_THREE)});
    SetBindings(Action::SelectBareHands, {Key(KEY_FOUR)});
    SetBindings(Action::SelectApple, {Key(KEY_FIVE)});
    SetBindings(Action::SelectFeeder, {Key(KEY_SIX)});
    SetBindings(Action::SelectSlot7, {Key(KEY_SEVEN)});
    SetBindings(Action::SelectSlot8, {Key(KEY_EIGHT)});
    SetBindings(Action::SelectSlot9, {Key(KEY_NINE)});
    SetBindings(Action::Statistics, {Key(KEY_TAB)});
    SetBindings(Action::PetCollection, {Key(KEY_P), Key(KEY_GRAVE)});
    SetBindings(Action::Crafting, {Key(KEY_C)});
    SetBindings(Action::WorldMap, {Key(KEY_M)});
    SetBindings(Action::Interact, {Key(KEY_G)});
    SetBindings(Action::Build, {Key(KEY_B)});
    SetBindings(Action::Journal, {Key(KEY_J)});
    SetBindings(Action::Bestiary, {Key(KEY_L)});
    SetBindings(Action::Mount, {Key(KEY_LEFT_CONTROL)});
    SetBindings(Action::Pause, {Key(KEY_ESCAPE)});
    SetBindings(Action::ToggleFullscreen, {Key(KEY_F11)});
    SetBindings(Action::ToggleDebug, {Key(KEY_F3)});
    SetBindings(Action::MenuUp, {Key(KEY_W), Key(KEY_UP)});
    SetBindings(Action::MenuDown, {Key(KEY_S), Key(KEY_DOWN)});
    SetBindings(Action::MenuLeft, {Key(KEY_A), Key(KEY_LEFT)});
    SetBindings(Action::MenuRight, {Key(KEY_D), Key(KEY_RIGHT)});
    SetBindings(Action::MenuConfirm, {Key(KEY_ENTER), Key(KEY_KP_ENTER), Key(KEY_SPACE)});
    SetBindings(Action::MenuBack, {Key(KEY_ESCAPE)});
}

void InputManager::Update() {
    mouse_ = GetMousePosition();
    altDown_ = IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);
    ctrlDown_ = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
}

bool InputManager::IsDown(Action action) const {
    for (const InputBinding& b : bindings_[Index(action)]) {
        if (b.device == InputBinding::Device::Keyboard ? IsKeyDown(b.code) : IsMouseButtonDown(b.code)) return true;
    }
    return false;
}

bool InputManager::IsPressed(Action action) const {
    const bool enterPressed = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    if (action == Action::ToggleFullscreen && altDown_ && enterPressed) return true;
    if (action == Action::MenuConfirm && altDown_) return false;  // Alt+Enter is reserved for fullscreen

    for (const InputBinding& b : bindings_[Index(action)]) {
        if (b.device == InputBinding::Device::Keyboard ? IsKeyPressed(b.code) : IsMouseButtonPressed(b.code)) {
            return true;
        }
    }
    return false;
}

bool InputManager::IsReleased(Action action) const {
    for (const InputBinding& b : bindings_[Index(action)]) {
        if (b.device == InputBinding::Device::Keyboard ? IsKeyReleased(b.code) : IsMouseButtonReleased(b.code)) {
            return true;
        }
    }
    return false;
}

Vector2 InputManager::MoveVector() const {
    return NormalizeMoveInput(IsDown(Action::MoveUp), IsDown(Action::MoveDown), IsDown(Action::MoveLeft),
                              IsDown(Action::MoveRight));
}

void InputManager::SetBindings(Action action, std::vector<InputBinding> bindings) {
    bindings_[Index(action)] = std::move(bindings);
}

const std::vector<InputBinding>& InputManager::Bindings(Action action) const { return bindings_[Index(action)]; }

bool InputManager::Rebindable(Action a) {
    return a != Action::Pause && a != Action::MenuUp && a != Action::MenuDown && a != Action::MenuLeft && a != Action::MenuRight &&
           a != Action::MenuConfirm && a != Action::MenuBack && a != Action::Count;
}

const char* InputManager::ActionLabel(Action a) {
    switch (a) {
        case Action::MoveUp: return "Move Up";
        case Action::MoveLeft: return "Move Left";
        case Action::MoveDown: return "Move Down";
        case Action::MoveRight: return "Move Right";
        case Action::UseTool: return "Use / Attack";
        case Action::CommandPet: return "Command Pet";
        case Action::PetSkill1: return "Pet Skill Q";
        case Action::PetSkill2: return "Pet Skill E / Talk";
        case Action::PetSkill3: return "Pet Skill F";
        case Action::PetUltimate: return "Pet Ultimate R";
        case Action::RecallPet: return "Recall Pet";
        case Action::Sprint: return "Sprint";
        case Action::SelectSword: return "Hotbar 1";
        case Action::SelectAxe: return "Hotbar 2";
        case Action::SelectPickaxe: return "Hotbar 3";
        case Action::SelectBareHands: return "Hotbar 4";
        case Action::SelectApple: return "Hotbar 5";
        case Action::SelectFeeder: return "Hotbar 6";
        case Action::SelectSlot7: return "Hotbar 7";
        case Action::SelectSlot8: return "Hotbar 8";
        case Action::SelectSlot9: return "Hotbar 9";
        case Action::Statistics: return "Inventory";
        case Action::PetCollection: return "Pet Collection";
        case Action::Crafting: return "Crafting";
        case Action::WorldMap: return "World Map";
        case Action::Interact: return "Interact / Feed";
        case Action::Build: return "Build";
        case Action::Journal: return "Quest Journal";
        case Action::Bestiary: return "Bestiary";
        case Action::Mount: return "Ride Pet";
        case Action::ToggleFullscreen: return "Fullscreen";
        case Action::ToggleDebug: return "Debug Overlay";
        default: return "";
    }
}

const char* InputManager::ActionKey(Action a) {
    static const char* kKeys[] = {"moveUp", "moveLeft", "moveDown", "moveRight", "useTool", "commandPet", "petSkill1", "petSkill2",
                                  "petSkill3", "petUltimate", "recallPet", "sprint", "hotbar1", "hotbar2", "hotbar3", "hotbar4",
                                  "hotbar5", "hotbar6", "hotbar7", "hotbar8", "hotbar9", "inventory", "petCollection", "crafting",
                                  "worldMap", "interact", "build", "journal", "bestiary", "mount", "pause", "fullscreen", "debug",
                                  "menuUp", "menuDown", "menuLeft", "menuRight", "menuConfirm", "menuBack"};
    static_assert(sizeof(kKeys) / sizeof(kKeys[0]) == static_cast<std::size_t>(Action::Count), "one key per action");
    return kKeys[static_cast<std::size_t>(a)];
}

std::string InputManager::BindingName(InputBinding b) {
    if (b.device == InputBinding::Device::Mouse) {
        switch (b.code) {
            case MOUSE_BUTTON_LEFT: return "Left Mouse";
            case MOUSE_BUTTON_RIGHT: return "Right Mouse";
            case MOUSE_BUTTON_MIDDLE: return "Middle Mouse";
            default: return "Mouse " + std::to_string(b.code + 1);
        }
    }
    const int k = b.code;
    if ((k >= KEY_A && k <= KEY_Z) || (k >= KEY_ZERO && k <= KEY_NINE)) return std::string(1, static_cast<char>(k));
    if (k >= KEY_F1 && k <= KEY_F12) return "F" + std::to_string(k - KEY_F1 + 1);
    if (k >= KEY_KP_0 && k <= KEY_KP_9) return "Num " + std::to_string(k - KEY_KP_0);
    switch (k) {
        case KEY_SPACE: return "Space";
        case KEY_ENTER: return "Enter";
        case KEY_TAB: return "Tab";
        case KEY_BACKSPACE: return "Backspace";
        case KEY_INSERT: return "Insert";
        case KEY_DELETE: return "Delete";
        case KEY_HOME: return "Home";
        case KEY_END: return "End";
        case KEY_PAGE_UP: return "Page Up";
        case KEY_PAGE_DOWN: return "Page Down";
        case KEY_UP: return "Up";
        case KEY_DOWN: return "Down";
        case KEY_LEFT: return "Left";
        case KEY_RIGHT: return "Right";
        case KEY_CAPS_LOCK: return "Caps Lock";
        case KEY_LEFT_SHIFT: return "Left Shift";
        case KEY_RIGHT_SHIFT: return "Right Shift";
        case KEY_LEFT_CONTROL: return "Left Ctrl";
        case KEY_RIGHT_CONTROL: return "Right Ctrl";
        case KEY_LEFT_ALT: return "Left Alt";
        case KEY_RIGHT_ALT: return "Right Alt";
        case KEY_GRAVE: return "`";
        case KEY_MINUS: return "-";
        case KEY_EQUAL: return "=";
        case KEY_LEFT_BRACKET: return "[";
        case KEY_RIGHT_BRACKET: return "]";
        case KEY_BACKSLASH: return "\\";
        case KEY_SEMICOLON: return ";";
        case KEY_APOSTROPHE: return "'";
        case KEY_COMMA: return ",";
        case KEY_PERIOD: return ".";
        case KEY_SLASH: return "/";
        case KEY_KP_ENTER: return "Num Enter";
        default: return "Key " + std::to_string(k);
    }
}

namespace {
bool Same(const InputBinding& a, const InputBinding& b) { return a.device == b.device && a.code == b.code; }
bool ValidBinding(const InputBinding& b) {
    if (b.device == InputBinding::Device::Mouse) return b.code >= 0 && b.code <= MOUSE_BUTTON_BACK;
    return b.code > 0 && b.code <= KEY_KB_MENU && b.code != KEY_ESCAPE;
}
int Encode(const InputBinding& b) { return b.device == InputBinding::Device::Mouse ? -(b.code + 1) : b.code; }
InputBinding Decode(int v) { return v < 0 ? Mouse(-v - 1) : Key(v); }
}  // namespace

bool InputManager::Rebind(Action action, InputBinding binding) {
    if (!Rebindable(action) || !ValidBinding(binding)) return false;
    std::vector<InputBinding>& mine = bindings_[Index(action)];
    for (int i = 0; i < static_cast<int>(Action::Count); ++i) {
        const Action other = static_cast<Action>(i);
        if (other == action || !Rebindable(other)) continue;
        std::vector<InputBinding>& theirs = bindings_[Index(other)];
        for (std::size_t j = 0; j < theirs.size(); ++j) {
            if (!Same(theirs[j], binding)) continue;
            if (!mine.empty() && std::none_of(theirs.begin(), theirs.end(), [&](const InputBinding& t) { return Same(t, mine.front()); })) {
                theirs[j] = mine.front();  // swap
            } else {
                theirs.erase(theirs.begin() + static_cast<std::ptrdiff_t>(j));
            }
            break;
        }
    }
    mine = {binding};
    return true;
}

std::vector<std::pair<std::string, std::vector<int>>> InputManager::ExportOverrides() const {
    static const InputManager kDefaults;
    std::vector<std::pair<std::string, std::vector<int>>> out;
    for (int i = 0; i < static_cast<int>(Action::Count); ++i) {
        const Action a = static_cast<Action>(i);
        if (!Rebindable(a)) continue;
        const auto& now = Bindings(a);
        const auto& def = kDefaults.Bindings(a);
        const bool same = now.size() == def.size() && std::equal(now.begin(), now.end(), def.begin(), Same);
        if (same) continue;
        std::vector<int> codes;
        for (const InputBinding& b : now) codes.push_back(Encode(b));
        out.push_back({ActionKey(a), std::move(codes)});
    }
    return out;
}

void InputManager::ApplyOverrides(const std::vector<std::pair<std::string, std::vector<int>>>& overrides) {
    ResetDefaults();
    std::array<bool, static_cast<std::size_t>(Action::Count)> chosen{};
    for (const auto& [key, codes] : overrides) {
        for (int i = 0; i < static_cast<int>(Action::Count); ++i) {
            const Action a = static_cast<Action>(i);
            if (!Rebindable(a) || key != ActionKey(a)) continue;
            std::vector<InputBinding> list;
            for (int v : codes) {
                if (ValidBinding(Decode(v))) list.push_back(Decode(v));
            }
            SetBindings(a, std::move(list));
            chosen[Index(a)] = true;
        }
    }
    for (int i = 0; i < static_cast<int>(Action::Count); ++i) {
        const Action a = static_cast<Action>(i);
        if (!Rebindable(a) || chosen[Index(a)]) continue;
        std::vector<InputBinding>& mine = bindings_[Index(a)];
        mine.erase(std::remove_if(mine.begin(), mine.end(), [&](const InputBinding& b) {
            for (int k = 0; k < static_cast<int>(Action::Count); ++k) {
                const auto& theirs = bindings_[static_cast<std::size_t>(k)];
                if (chosen[static_cast<std::size_t>(k)] && std::any_of(theirs.begin(), theirs.end(), [&](const InputBinding& t) { return Same(t, b); })) return true;
            }
            return false;
        }), mine.end());
    }
}

Vector2 InputManager::NormalizeMoveInput(bool up, bool down, bool left, bool right) {
    float x = 0.0f;
    float y = 0.0f;
    if (left) x -= 1.0f;
    if (right) x += 1.0f;
    if (up) y -= 1.0f;
    if (down) y += 1.0f;
    const float lengthSq = x * x + y * y;
    if (lengthSq <= 0.0f) return {0.0f, 0.0f};
    const float inv = 1.0f / std::sqrt(lengthSq);
    return {x * inv, y * inv};
}

}  // namespace elymon
