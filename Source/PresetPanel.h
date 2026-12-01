#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <utility>

#include "PresetManager.h"
#include "PreDropTheme.h"

/** The keys on the presets panel, in the order they sit: PRESET's three, then FILES'. */
enum class PresetPanelKey { save, update, remove, importFile, exportFile, folder };

/**
    Where everything on the presets panel goes. The plate is laid out in
    design pixels (its top left is 0, 0) at the editor's 360 px width, and
    toView() places it on the face: under the preset window, across the
    face's middle, kept on the face, at the face's scale.
*/
class PresetPlateLayout
{
public:
    static constexpr float plateW = 270.0f;
    static constexpr float pad    = 14.0f;
    static constexpr float headH  = 18.0f;
    static constexpr float rowH   = 20.0f;
    static constexpr float keyH   = 18.0f;
    static constexpr float keyGap = 5.0f;
    static constexpr int   mostRows = 9;   // the list scrolls past these
    static constexpr float libraryHeadingY = 38.0f;
    static constexpr float listY  = libraryHeadingY + headH;

    /** `numRows` in the list, scrolled by `scroll` design px, the plate's top
        wanted at `anchorY`, on a face `viewW` x `viewH` px. */
    PresetPlateLayout (int numRows, float scroll, float anchorY, int viewW, int viewH) noexcept
        : rows (numRows), scrolled (scroll), anchor (anchorY), width ((float) viewW), height ((float) viewH) {}

    float scale() const noexcept { return width / 360.0f; }

    // From the top down: the list, PRESET's heading and keys, FILES' heading and keys.
    float listHeight() const noexcept     { return (float) juce::jlimit (4, mostRows, rows) * rowH + 6.0f; }
    float presetHeadingY() const noexcept { return listY + listHeight() + 8.0f; }
    float presetKeysY() const noexcept    { return presetHeadingY() + headH; }
    float filesHeadingY() const noexcept  { return presetKeysY() + keyH + 6.0f; }
    float filesKeysY() const noexcept     { return filesHeadingY() + headH; }
    float plateHeight() const noexcept    { return filesKeysY() + keyH + pad; }

    juce::Rectangle<float> plate() const noexcept               { return { 0.0f, 0.0f, plateW, plateHeight() }; }
    juce::Rectangle<float> heading (float y) const noexcept     { return { pad, y, plateW - 2.0f * pad, headH }; }
    juce::Rectangle<float> closeCross() const noexcept          { return { plateW - 36.0f, 7.0f, 22.0f, 22.0f }; }
    juce::Rectangle<float> listWindow() const noexcept          { return { pad, listY, plateW - 2.0f * pad, listHeight() }; }
    juce::Rectangle<float> listInside() const noexcept          { return listWindow().reduced (3.0f); }

    /** How far the list can scroll, in design px. */
    float mostScroll() const noexcept { return juce::jmax (0.0f, (float) rows * rowH - listInside().getHeight()); }

    /** Row `index` of the list, scrolled (it may lie outside the list's window). */
    juce::Rectangle<float> row (int index) const noexcept
    {
        const auto list = listInside();
        return { list.getX(), list.getY() + (float) index * rowH - scrolled, list.getWidth(), rowH };
    }

    /** Key `index` (see PresetPanelKey): three to a row. */
    juce::Rectangle<float> key (int index) const noexcept
    {
        const int   inRow = index % 3;
        const float y     = index < 3 ? presetKeysY() : filesKeysY();
        const float w     = (plateW - 2.0f * pad - 2.0f * keyGap) / 3.0f;
        return { pad + (float) inRow * (w + keyGap), y, w, keyH };
    }

    /** `onPlate` where it is on the face, in its pixels. */
    juce::Rectangle<float> toView (juce::Rectangle<float> onPlate) const noexcept
    {
        const float s     = scale();
        const float faceH = height / juce::jmax (0.01f, s);
        const float top   = juce::jlimit (6.0f, juce::jmax (6.0f, faceH - plateHeight() - 6.0f), anchor);
        return onPlate.translated ((360.0f - plateW) * 0.5f, top) * s;
    }

private:
    int   rows;
    float scrolled;
    float anchor;
    float width;
    float height;
};

/** The presets panel's painted parts. */
namespace PresetPanelParts
{
    inline juce::String keyLegend (PresetPanelKey k)
    {
        switch (k)
        {
            case PresetPanelKey::save:       return "SAVE AS";
            case PresetPanelKey::update:     return "UPDATE";
            case PresetPanelKey::remove:     return "DELETE";
            case PresetPanelKey::importFile: return "IMPORT";
            case PresetPanelKey::exportFile: return "EXPORT";
            case PresetPanelKey::folder:     return "FOLDER";
        }
        return {};
    }

    /** A section's engraved name, with `note` (if any) at its right. */
    inline void paintHeading (juce::Graphics& g, const juce::String& name, const juce::String& note,
                              juce::Rectangle<float> r, float s, const Zanders::Theme& t)
    {
        g.setFont (PreDrop::Fonts::sans (10.0f * s, true, 0.16f));
        Zanders::Draw::engravedText (g, name, r, juce::Justification::centredLeft, t.ink.muted, t, s);
        if (note.isNotEmpty())
        {
            g.setFont (PreDrop::Fonts::sans (10.0f * s, false, 0.02f));
            g.setColour (t.ink.muted);
            g.drawText (Zanders::Fonts::fitted (g.getCurrentFont(), note, r.getWidth() * 0.6f), r, juce::Justification::centredRight, false);
        }
    }

    /** A push key: greyed out when it can't act, lit under the mouse, lower while pressed. */
    inline void paintKey (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& legend,
                          bool enabled, bool hot, bool down, float s, const Zanders::Theme& t)
    {
        juce::Graphics::ScopedSaveState saved (g);
        if (! enabled)
            g.setOpacity (0.45f);
        Zanders::Draw::key (g, r, down, t, s);
        g.setFont (PreDrop::Fonts::sans (9.5f * s, true, 0.14f));
        g.setColour (hot ? t.key.legend : t.key.legend.withAlpha (0.82f));
        g.drawText (legend, r.translated (0.0f, down ? 1.0f * s : 0.0f), juce::Justification::centred, false);
    }

    /** The close cross, darker under the mouse. */
    inline void paintCross (juce::Graphics& g, juce::Rectangle<float> r, bool hot, float s, const Zanders::Theme& t)
    {
        const auto c = r.getCentre();
        const float arm = 5.0f * s;
        juce::Path cross;
        cross.startNewSubPath (c.x - arm, c.y - arm);
        cross.lineTo (c.x + arm, c.y + arm);
        cross.startNewSubPath (c.x + arm, c.y - arm);
        cross.lineTo (c.x - arm, c.y + arm);
        g.setColour (hot ? t.ink.strong : t.ink.regular);
        g.strokePath (cross, juce::PathStrokeType (1.6f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

/**
    PresetPanel: the presets, on a small plate of their own screwed on over
    the face (dimmed under it) just under the preset window, as the Zanders
    plug-ins' settings are. The list shows up to nine rows and scrolls.

    Under LIBRARY, a black window lists Init (the default sound) and then
    every preset in the folder, PreDrop's own marked FACTORY; an LED is lit
    by the one in use. A click loads one and keeps the panel open, so each
    can be heard; a double-click loads it and closes the panel. The wheel
    scrolls the list, and the up and down arrow keys load the one before or
    after.

    Under PRESET, keys for the one in use: SAVE AS, UPDATE and DELETE (the
    last two greyed out when no saved preset is in use). Under FILES: IMPORT,
    EXPORT and FOLDER. What the keys do is the owner's (see Handlers).

    The cross, Escape, Return or a click outside the plate closes it.
*/
class PresetPanel final : public juce::Component
{
public:
    using Key = PresetPanelKey;
    static constexpr int numKeys = 6;

    struct Handlers
    {
        std::function<void (const juce::File&)> load;   // an empty File: Init
        std::function<void (Key)> key;
        std::function<void()>     closed;
    };

    PresetPanel (PresetManager& p, Handlers h) : presets (p), handlers (std::move (h))
    {
        setWantsKeyboardFocus (true);
        setTitle ("Presets");
        reload();
    }

    /** Where the plate's top goes, in the editor's design pixels (under the preset window). */
    void setAnchor (float designY) { anchorY = designY; repaint(); }

    /** Re-reads the folder and the preset in use. */
    void reload()
    {
        presets.installFactoryPresets();   // the first time only
        files   = presets.getPresets();
        current = presets.getCurrentName();
        scrollBy (0.0f);
        repaint();
    }

    // The rows: 0 is Init, then each preset in the folder.
    int  getNumRows() const noexcept           { return files.size() + 1; }
    juce::String getRowName (int row) const    { return row == 0 ? juce::String ("Init") : files[row - 1].getFileNameWithoutExtension(); }
    bool isRowCurrent (int row) const          { return row == 0 ? current.isEmpty() : getRowName (row) == current; }
    bool isFactory (int row) const
    {
        if (row == 0)
            return false;
        const auto name = getRowName (row);
        const auto& factory = PresetManager::factoryPresets();
        return std::any_of (factory.begin(), factory.end(), [&name] (const auto& f) { return name == f.name; });
    }

    bool isKeyEnabled (Key k) const
    {
        if (k == Key::update || k == Key::remove)
            return presets.currentIsSaved();
        if (k == Key::folder)
            return presets.getFolder().isDirectory();
        return true;
    }

    /** Where row `row` is, in this component (empty when scrolled out of the window). */
    juce::Rectangle<float> rowBounds (int row) const
    {
        const auto plate = layout();
        const auto r = plate.row (row);
        const auto list = plate.listInside();
        if (r.getBottom() <= list.getY() || r.getY() >= list.getBottom())
            return {};
        return plate.toView (r.getIntersection (list));
    }

    juce::Rectangle<float> keyBounds (Key k) const   { const auto plate = layout(); return plate.toView (plate.key ((int) k)); }
    juce::Rectangle<float> closeBounds() const       { const auto plate = layout(); return plate.toView (plate.closeCross()); }
    juce::Rectangle<float> plateBounds() const       { const auto plate = layout(); return plate.toView (plate.plate()); }

    void focus()
    {
        if (isShowing())
            grabKeyboardFocus();
    }

    void close() const
    {
        if (handlers.closed != nullptr)
            handlers.closed();   // deletes this
    }

    /** Loads row `row` (Init for 0). */
    void loadRow (int row)
    {
        if (row < 0 || row >= getNumRows() || handlers.load == nullptr)
            return;
        handlers.load (row == 0 ? juce::File() : files[row - 1]);
        reload();
        showRow (row);
    }

    void pressKey (Key k) const
    {
        if (isKeyEnabled (k) && handlers.key != nullptr)
            handlers.key (k);
    }

    //==============================================================================
    void paint (juce::Graphics& g) override
    {
        using namespace PreDrop;
        using Layout = PresetPlateLayout;
        const auto plate = layout();
        const float s = plate.scale();
        const auto& t = Zanders::theme();
        g.fillAll (juce::Colours::black.withAlpha (0.5f));

        // A plate of its own, screwed on.
        const auto onFace = plate.toView (plate.plate());
        juce::Path outline;
        outline.addRoundedRectangle (onFace, 6.0f * s);
        juce::DropShadow (juce::Colours::black.withAlpha (0.6f), juce::roundToInt (24.0f * s), { 0, juce::roundToInt (8.0f * s) })
            .drawForPath (g, outline);
        Zanders::Draw::faceplate (g, onFace, t, s);

        // The title, the cross and a divider under them.
        g.setFont (Fonts::sans (12.0f * s, true, 0.24f));
        Zanders::Draw::engravedText (g, "PRESETS", plate.toView ({ 24.0f, 7.0f, 160.0f, 22.0f }),
                                     juce::Justification::centredLeft, t.ink.strong, t, s);
        PresetPanelParts::paintCross (g, plate.toView (plate.closeCross()), crossHot, s, t);
        const auto rule = plate.toView ({ Layout::pad, 34.0f, Layout::plateW - 2.0f * Layout::pad, 1.0f });
        Zanders::Draw::engravedLineH (g, rule.getX(), rule.getRight(), rule.getY(), t, s);

        const auto count = juce::String (files.size()) + (files.size() == 1 ? " preset" : " presets");
        PresetPanelParts::paintHeading (g, "LIBRARY", count, plate.toView (plate.heading (Layout::libraryHeadingY)), s, t);
        paintList (g, plate, t);

        const auto inUse = current.isEmpty() ? juce::String ("none in use") : current;
        PresetPanelParts::paintHeading (g, "PRESET", inUse, plate.toView (plate.heading (plate.presetHeadingY())), s, t);
        PresetPanelParts::paintHeading (g, "FILES", {}, plate.toView (plate.heading (plate.filesHeadingY())), s, t);
        for (int k = 0; k < numKeys; ++k)
        {
            const auto key = (Key) k;
            const bool enabled = isKeyEnabled (key);
            const bool hot = enabled && hotKey == k;
            PresetPanelParts::paintKey (g, plate.toView (plate.key (k)), PresetPanelParts::keyLegend (key),
                                        enabled, hot, hot && pressedKey == k, s, t);
        }
    }

    void resized() override
    {
        scrollBy (0.0f);
    }

    void parentSizeChanged() override
    {
        if (const auto* parent = getParentComponent())
            setBounds (parent->getLocalBounds());
    }

    //==============================================================================
    void mouseMove (const juce::MouseEvent& e) override
    {
        const int  row   = rowAt (e.position);
        const int  key   = keyAt (e.position);
        const bool cross = closeBounds().contains (e.position);
        if (row == hotRow && key == hotKey && cross == crossHot)
            return;
        hotRow   = row;
        hotKey   = key;
        crossHot = cross;
        repaint();
    }

    void mouseExit (const juce::MouseEvent&) override
    {
        hotRow   = -1;
        hotKey   = -1;
        crossHot = false;
        repaint();
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        pressedKey = keyAt (e.position);
        repaint();
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        const int down = std::exchange (pressedKey, -1);
        repaint();
        if (e.mouseWasDraggedSinceMouseDown())
            return;
        if (const int key = keyAt (e.position); key >= 0 && key == down)
            pressKey ((Key) key);
        else if (const int row = rowAt (e.position); row >= 0)
            loadRow (row);
        else if (closeBounds().contains (e.position) || ! plateBounds().contains (e.position))
            close();
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        if (rowAt (e.position) >= 0)
            close();   // the first click loaded it
    }

    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override
    {
        scrollBy (-wheel.deltaY * PresetPlateLayout::rowH * 6.0f);
    }

    bool keyPressed (const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::escapeKey || key == juce::KeyPress::returnKey)
        {
            close();
            return true;
        }
        if (key == juce::KeyPress::upKey || key == juce::KeyPress::downKey)
        {
            int row = 0;
            while (row < getNumRows() && ! isRowCurrent (row))
                ++row;
            const int step = key == juce::KeyPress::upKey ? -1 : 1;
            loadRow (row >= getNumRows() ? 0 : juce::jlimit (0, getNumRows() - 1, row + step));
            return true;
        }
        return false;
    }

private:
    PresetPlateLayout layout() const noexcept
    {
        return { getNumRows(), scroll, anchorY, getWidth(), getHeight() };
    }

    int rowAt (juce::Point<float> p) const
    {
        for (int row = 0; row < getNumRows(); ++row)
            if (rowBounds (row).contains (p))
                return row;
        return -1;
    }

    int keyAt (juce::Point<float> p) const
    {
        for (int k = 0; k < numKeys; ++k)
            if (keyBounds ((Key) k).contains (p))
                return k;
        return -1;
    }

    void scrollBy (float delta)
    {
        scroll = juce::jlimit (0.0f, layout().mostScroll(), scroll + delta);
        repaint();
    }

    /** Scrolls just enough to show row `row`. */
    void showRow (int row)
    {
        const auto plate = layout();
        const auto list = plate.listInside();
        const auto r = plate.row (row);
        if (r.getY() < list.getY())
            scrollBy (r.getY() - list.getY());
        else if (r.getBottom() > list.getBottom())
            scrollBy (r.getBottom() - list.getBottom());
    }

    void paintList (juce::Graphics& g, const PresetPlateLayout& plate, const Zanders::Theme& t) const
    {
        using namespace PreDrop;
        const float s = plate.scale();
        const auto window = plate.toView (plate.listWindow());
        Zanders::Draw::recess (g, window, 3.0f * s, t.cut.window, t, s);

        juce::Graphics::ScopedSaveState saved (g);
        g.reduceClipRegion (plate.toView (plate.listInside()).toNearestInt());
        for (int row = 0; row < getNumRows(); ++row)
        {
            const auto r = plate.toView (plate.row (row));
            if (r.getBottom() < window.getY() || r.getY() > window.getBottom())
                continue;
            const bool on = isRowCurrent (row);
            if (row == hotRow)
            {
                g.setColour (juce::Colours::white.withAlpha (0.07f));
                g.fillRoundedRectangle (r.reduced (1.0f * s), 2.0f * s);
            }
            if (row == 1)   // Init above the presets, set apart
            {
                g.setColour (juce::Colours::white.withAlpha (0.08f));
                g.fillRect (r.withHeight (Zanders::Draw::hairline (s)).withTrimmedLeft (8.0f * s).withTrimmedRight (8.0f * s));
            }

            auto inner = r.reduced (8.0f * s, 0.0f);
            const auto lamp = inner.removeFromLeft (12.0f * s);
            if (on)
                Zanders::Draw::statusLamp (g, lamp.getCentre(), 6.0f * s, t.led.status, s);
            else
            {
                g.setColour (t.key.lampOff);
                g.fillEllipse (juce::Rectangle (5.0f * s, 5.0f * s).withCentre (lamp.getCentre()));
            }
            inner.removeFromLeft (6.0f * s);

            if (isFactory (row))
            {
                g.setFont (Fonts::sans (9.0f * s, true, 0.14f));
                g.setColour (t.cut.idle.withAlpha (0.55f));
                g.drawText ("FACTORY", inner.removeFromRight (52.0f * s), juce::Justification::centredRight, false);
            }
            else if (row == 0)
            {
                g.setFont (Fonts::sans (9.0f * s, true, 0.14f));
                g.setColour (t.cut.idle.withAlpha (0.55f));
                g.drawText ("DEFAULT SOUND", inner.removeFromRight (80.0f * s), juce::Justification::centredRight, false);
            }

            g.setFont (Fonts::sans (12.0f * s, on, 0.04f));
            g.setColour (on || row == hotRow ? t.key.legend : t.cut.idle);
            g.drawText (Zanders::Fonts::fitted (g.getCurrentFont(), getRowName (row), inner.getWidth()), inner,
                        juce::Justification::centredLeft, false);
        }

        // A thin bar at the right when the list scrolls.
        const auto inside = plate.listInside();
        const float total = (float) getNumRows() * PresetPlateLayout::rowH;
        if (total > inside.getHeight())
        {
            const float h = inside.getHeight() * inside.getHeight() / total;
            const float y = inside.getY() + (inside.getHeight() - h) * scroll / (total - inside.getHeight());
            g.setColour (t.cut.idle.withAlpha (0.35f));
            g.fillRoundedRectangle (plate.toView ({ inside.getRight() - 4.0f, y, 2.5f, h }), 1.25f * s);
        }
    }

    PresetManager&          presets;
    Handlers                handlers;
    float anchorY    = 50.0f;  // design pixels: the plate's top
    juce::Array<juce::File> files;
    juce::String            current;
    float scroll     = 0.0f;   // design pixels
    int   hotRow     = -1;
    int   hotKey     = -1;
    int   pressedKey = -1;
    bool  crossHot   = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetPanel)
};
