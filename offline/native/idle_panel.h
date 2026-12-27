#pragma once
// The Idle Gains window (UITimeGainPanel) without the Quick Return: its gains are part of the idle ones now
// (kHangUpSpeed), so one button is left, Receive, in the middle. Included after extra_heroes_runtime.h. Unity thread only.

namespace idle_panel {

using UpdatePageOriginal = void (*)(Obj, Method);
UpdatePageOriginal original_update_page = nullptr;

inline bool one_button(backup_ui::Ui& ui, Obj panel) {
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), panel, nullptr, "Idle window");
    Obj quick = root ? ui.find(root, "Content/Obj/Quick/btnQuickReturn") : nullptr;  // only it: the picture on top is beside it
    Obj gain = root ? ui.find(root, "Content/Obj/Gain") : nullptr, receive = gain ? ui.find(gain, "btnReceive") : nullptr;
    UnityVector3 at{}, group{};
    if (!quick || !receive || !extra_heroes::read_vector(ui, gain, "get_localPosition", group) || !extra_heroes::read_vector(ui, receive, "get_localPosition", at)) return fail("Idle window has an unexpected shape");
    // "Full in" says nothing next to "Full!".
    Obj full = ui.find(root, "Content/Obj/Title/Full"), caption = ui.find(root, "Content/Obj/Title/txtTime");
    Obj shown = full ? ui.call(find_method(ui.game, "get_activeSelf", {}), ui.go(full), nullptr, "Idle window full") : nullptr;
    if (shown && caption) ui.active(ui.go(caption), !*static_cast<uint8_t*>(api.object_unbox(shown)));
    return ui.active(ui.go(quick), false) && ui.position(ui.go(receive), -group.x, at.y, at.z);
}

// UITimeGainPanel.UpdatePage(): on opening and at every refresh.
void update_page_hook(Obj self, Method method) {
    original_update_page(self, method);
    if (!self) return;
    const std::string saved = last_error;
    { backup_ui::Ui ui; ui.keep(self); if (!one_button(ui, self)) LOGE("Quick Return still shown: %s", last_error.c_str()); }
    last_error = saved;
}

}  // namespace idle_panel
