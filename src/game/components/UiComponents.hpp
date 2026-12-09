#pragma once
#include <cstdint>
#include <string>

namespace game {

    // виджет = UiRect + UiBox, UiLabel или UiButton
    enum class UiAnchor : std::uint8_t { TopLeft, Center };   // откуда отсчитывать x, y
    struct UiRect { UiAnchor anchor; float x; float y; float width; float height; };

    enum class UiFill : std::uint8_t { Dim, Panel, Field };   // в порядке рисования
    struct UiBox { UiFill fill; };

    enum class UiTone : std::uint8_t { Text, Title, Error };
    struct UiLabel { std::string text; int size; UiTone tone; bool centered; };

    enum class UiCommand : std::uint8_t {
        NextLevel, Restart, Menu, ChooseHost, ChooseJoin, SelectLevel, Start
    };
    struct UiButton {
        std::string text;
        UiCommand command;
        int value;       // параметр команды, например номер уровня
        bool selected;
        int hotkey;      // код клавиши, 0 если нет
    };
    struct UiClicked {};   // кнопку нажали; живёт до следующего прохода UiSystem

    // метки владельца, чтобы каждый убирал только свои виджеты
    struct LevelEndWidget {};
    struct WaitingWidget {};

}
