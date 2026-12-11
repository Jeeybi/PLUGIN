#include "PluginEditor.h"

#ifndef JucePlugin_VersionString
 #define JucePlugin_VersionString "1.0.0"
#endif
#include "FontData.h"
#include "Lang.h"

// ==================================================================
// Idioma y ajustes globales
// ==================================================================
namespace i18n
{
    static std::atomic<int> currentLang { 0 };

    int getLang() { return currentLang.load(); }
    void setLang (int lang) { currentLang = lang; }

    juce::String translate (const juce::String& english)
    {
        if (currentLang.load() != 1)
            return english;

        const auto& m = spanish();
        auto it = m.find (english.toStdString());
        return it != m.end() ? juce::String::fromUTF8 (it->second) : english;
    }
}

namespace
{
    juce::PropertiesFile::Options settingsOptions()
    {
        juce::PropertiesFile::Options o;
        o.applicationName = "RIFT";
        o.filenameSuffix = ".settings";
        o.folderName = "RIFT";
        o.osxLibrarySubFolder = "Application Support";
        o.commonToAllUsers = false;
        o.storageFormat = juce::PropertiesFile::storeAsXML;
        return o;
    }

    juce::String readSetting (const juce::String& key, const juce::String& def)
    {
        juce::PropertiesFile p (settingsOptions());
        return p.getValue (key, def);
    }

    void writeSetting (const juce::String& key, const juce::String& value)
    {
        juce::PropertiesFile p (settingsOptions());
        p.setValue (key, value);
        p.saveIfNeeded();
    }
}

// ==================================================================
// Temas
// ==================================================================
namespace
{
    using juce::Colour;

    Colour onColour (Colour fill)
    {
        return fill.getPerceivedBrightness() > 0.62f ? Colour (0xff0a0a10) : juce::Colours::white;
    }

    void drawSparkle (juce::Graphics& g, float cx, float cy, float r, Colour c)
    {
        juce::Path p;
        p.startNewSubPath (cx, cy - r);
        p.quadraticTo (cx, cy, cx + r, cy);
        p.quadraticTo (cx, cy, cx, cy + r);
        p.quadraticTo (cx, cy, cx - r, cy);
        p.quadraticTo (cx, cy, cx, cy - r);
        p.closeSubPath();

        g.setColour (c.withAlpha (0.22f));
        g.fillEllipse (cx - r * 1.2f, cy - r * 1.2f, r * 2.4f, r * 2.4f);
        g.setColour (c);
        g.fillPath (p);
    }
}

int getNumThemes() { return 7; }

Theme getTheme (int index)
{
    Theme t;

    auto knobs = [&t] (Colour a, Colour b, Colour c, Colour d, Colour e, Colour f, Colour g)
    {
        // orden: size, tone, width, curve, fade in, gap, low cut, depth, output
        t.knob[0] = a; t.knob[1] = b; t.knob[2] = c; t.knob[3] = d; t.knob[4] = c; t.knob[5] = b;
        t.knob[6] = e; t.knob[7] = f; t.knob[8] = g;
    };

    t.panelTint = juce::Colours::white;
    t.rec = Colour (0xffef4444);
    t.track = Colour (0xff1d1b2e);
    t.knobText = Colour (0xfff2f3ff);

    switch (juce::jlimit (0, 6, index))
    {
        default:
        case 0: // RIFT: indigo / cian, esquinas cortadas, destello blanco
            t.name = "Default"; t.title = "RIFT"; t.subtitle = "REVERSE SPACE ENGINE";
            t.bgTop = Colour (0xff090a16); t.bgBottom = Colour (0xff04040b);
            t.glowA = Colour (0xff5b4bff); t.glowB = Colour (0xff22d3ee);
            t.accent = Colour (0xff7c6cff); t.accent2 = Colour (0xffa78bfa); t.accent3 = Colour (0xff38d4f5);
            t.good = Colour (0xffa3e635);
            knobs (Colour (0xff7c6cff), Colour (0xff38bdf8), Colour (0xffa78bfa), Colour (0xff38d4f5),
                   Colour (0xffa3e635), Colour (0xff8b7bff), Colour (0xffbef264));
            t.text = Colour (0xfff2f3ff); t.textDim = Colour (0xff8e90b4);
            t.btnTop = Colour (0xff1d1e38); t.btnBot = Colour (0xff12132a); t.popupBg = Colour (0xff12132a);
            t.edgeA = Colour (0xff6d5dfc); t.edgeB = Colour (0xff38d4f5);
            t.wfTop = Colour (0xff0b0c1c); t.wfBottom = Colour (0xff05050e); t.grid = Colour (0x0fffffff);
            t.waveA1 = Colour (0xff3a2fd0); t.waveA2 = Colour (0xff7fa6ff);
            t.waveB1 = Colour (0xff38d4f5); t.waveB2 = Colour (0xff818cf8); t.flare = juce::Colours::white;
            t.cut = 14.0f; t.radius = 16.0f; t.pillRound = 1.0f; t.fx = 1; t.waveStyle = 0; t.logoStyle = 0;
            break;

        case 1: // ORBIT: planeta violeta con anillo
            t.name = "Orbit"; t.title = "RIFT"; t.subtitle = "REVERSE SPACE ENGINE";
            t.bgTop = Colour (0xff0d0620); t.bgBottom = Colour (0xff06030f);
            t.glowA = Colour (0xff7c3aed); t.glowB = Colour (0xffc084fc);
            t.accent = Colour (0xff8b5cf6); t.accent2 = Colour (0xffc084fc); t.accent3 = Colour (0xffa5b4fc);
            t.good = Colour (0xff86efac);
            knobs (Colour (0xff8b5cf6), Colour (0xffa78bfa), Colour (0xffc084fc), Colour (0xff818cf8),
                   Colour (0xffd8b4fe), Colour (0xff8b5cf6), Colour (0xffe9d5ff));
            t.text = Colour (0xfff3eeff); t.textDim = Colour (0xff9a8fc0);
            t.btnTop = Colour (0xff241a45); t.btnBot = Colour (0xff150e2c); t.popupBg = Colour (0xff150e2c);
            t.edgeA = Colour (0xff8b5cf6); t.edgeB = Colour (0xffc084fc);
            t.wfTop = Colour (0xff100824); t.wfBottom = Colour (0xff06030f); t.grid = Colour (0x0fffffff);
            t.waveA1 = Colour (0xff6d28d9); t.waveA2 = Colour (0xffe9d5ff);
            t.waveB1 = Colour (0xffa5b4fc); t.waveB2 = Colour (0xffc4b5fd); t.flare = juce::Colours::white;
            t.cut = 0.0f; t.radius = 22.0f; t.pillRound = 1.0f; t.fx = 2; t.waveStyle = 0; t.logoStyle = 0;
            break;

        case 2: // CARBON: monocromo acero
            t.name = "Carbon"; t.title = "RIFT"; t.subtitle = "REVERSE SPACE ENGINE";
            t.bgTop = Colour (0xff111113); t.bgBottom = Colour (0xff050506);
            t.glowA = Colour (0xff9ca3af); t.glowB = juce::Colours::white;
            t.accent = Colour (0xfff1f5f9); t.accent2 = Colour (0xff94a3b8); t.accent3 = juce::Colours::white;
            t.good = Colour (0xffe2e8f0);
            knobs (Colour (0xfff1f5f9), Colour (0xffcbd5e1), Colour (0xffe2e8f0), juce::Colours::white,
                   Colour (0xffcbd5e1), Colour (0xffe2e8f0), Colour (0xfff1f5f9));
            t.text = Colour (0xffeceef2); t.textDim = Colour (0xff8a8e99);
            t.btnTop = Colour (0xff26272b); t.btnBot = Colour (0xff161719); t.popupBg = Colour (0xff161719);
            t.edgeA = Colour (0xffa1a1aa); t.edgeB = Colour (0xff52525b);
            t.wfTop = Colour (0xff0c0c0e); t.wfBottom = Colour (0xff050506); t.grid = Colour (0x0dffffff);
            t.waveA1 = Colour (0xff9ca3af); t.waveA2 = juce::Colours::white;
            t.waveB1 = Colour (0xff94a3b8); t.waveB2 = Colour (0xffe2e8f0); t.flare = juce::Colours::white;
            t.cut = 9.0f; t.radius = 10.0f; t.pillRound = 0.35f; t.fx = 3; t.waveStyle = 1; t.logoStyle = 1;
            break;

        case 3: // TOXIC: verde neon, rejilla
            t.name = "Toxic"; t.title = "RIFT"; t.subtitle = "REVERSE SPACE ENGINE";
            t.bgTop = Colour (0xff050c06); t.bgBottom = Colour (0xff020503);
            t.glowA = Colour (0xff22c55e); t.glowB = Colour (0xff84ff3a);
            t.accent = Colour (0xff84ff3a); t.accent2 = Colour (0xffb8ff6a); t.accent3 = Colour (0xff2dffa0);
            t.good = Colour (0xff84ff3a);
            knobs (Colour (0xff84ff3a), Colour (0xff2dffa0), Colour (0xffb8ff6a), Colour (0xff84ff3a),
                   Colour (0xff2dffa0), Colour (0xffb8ff6a), Colour (0xff84ff3a));
            t.text = Colour (0xffeaffdc); t.textDim = Colour (0xff7fa072);
            t.btnTop = Colour (0xff12200f); t.btnBot = Colour (0xff0a1308); t.popupBg = Colour (0xff0a1308);
            t.edgeA = Colour (0xff84ff3a); t.edgeB = Colour (0xff2dffa0);
            t.wfTop = Colour (0xff061008); t.wfBottom = Colour (0xff030603); t.grid = Colour (0x1a84ff3a);
            t.waveA1 = Colour (0xff22c55e); t.waveA2 = Colour (0xffb8ff6a);
            t.waveB1 = Colour (0xff2dffa0); t.waveB2 = Colour (0xff84ff3a); t.flare = Colour (0xffe4ffc4);
            t.cut = 12.0f; t.radius = 8.0f; t.pillRound = 0.4f; t.fx = 4; t.waveStyle = 2; t.logoStyle = 2;
            break;

        case 4: // CRYSTAL: amatista con cristales
            t.name = "Crystal"; t.title = "RIFT"; t.subtitle = "REVERSE SPACE ENGINE";
            t.bgTop = Colour (0xff0c0818); t.bgBottom = Colour (0xff05030b);
            t.glowA = Colour (0xff7c3aed); t.glowB = Colour (0xff7dd3fc);
            t.accent = Colour (0xffa78bfa); t.accent2 = Colour (0xffd8b4fe); t.accent3 = Colour (0xff7dd3fc);
            t.good = Colour (0xff86efac);
            knobs (Colour (0xffa78bfa), Colour (0xff7dd3fc), Colour (0xffd8b4fe), Colour (0xff93c5fd),
                   Colour (0xffc4b5fd), Colour (0xffa78bfa), Colour (0xffe9d5ff));
            t.text = Colour (0xfff3f0ff); t.textDim = Colour (0xff9892bf);
            t.btnTop = Colour (0xff221a3e); t.btnBot = Colour (0xff140f28); t.popupBg = Colour (0xff140f28);
            t.edgeA = Colour (0xffa78bfa); t.edgeB = Colour (0xff7dd3fc);
            t.wfTop = Colour (0xff0e0a1d); t.wfBottom = Colour (0xff06040d); t.grid = Colour (0x0fffffff);
            t.waveA1 = Colour (0xff7c3aed); t.waveA2 = Colour (0xffe9d5ff);
            t.waveB1 = Colour (0xff7dd3fc); t.waveB2 = Colour (0xffbae6fd); t.flare = Colour (0xfff5f0ff);
            t.cut = 18.0f; t.radius = 14.0f; t.pillRound = 0.6f; t.fx = 5; t.waveStyle = 0; t.logoStyle = 0;
            break;

        case 5: // FROST: plata clara
            t.name = "Frost"; t.title = "RIFT"; t.subtitle = "REVERSE SPACE ENGINE";
            t.light = true;
            t.bgTop = Colour (0xffe9ebf1); t.bgBottom = Colour (0xffbfc4d0);
            t.glowA = juce::Colours::white; t.glowB = Colour (0xff9aa3c0);
            t.accent = Colour (0xff3b4166); t.accent2 = Colour (0xff6b7bb8); t.accent3 = Colour (0xff4f6bd8);
            t.good = Colour (0xff2f9e6e); t.rec = Colour (0xffdc2626);
            knobs (Colour (0xff3b4166), Colour (0xff4f6bd8), Colour (0xff6b7bb8), Colour (0xff3b4166),
                   Colour (0xff2f9e6e), Colour (0xff4f6bd8), Colour (0xff6b7bb8));
            t.text = Colour (0xff1a1b26); t.textDim = Colour (0xff5b5f74);
            t.track = Colour (0x33000000); t.knobText = juce::Colours::white;
            t.btnTop = Colour (0xfff5f6fa); t.btnBot = Colour (0xffd9dce6); t.popupBg = Colour (0xff1a1b26);
            t.panelTint = juce::Colours::black; t.panelAlphaTop = 0.07f; t.panelAlphaBot = 0.03f;
            t.edgeA = Colour (0xff6b7bb8); t.edgeB = Colour (0xff3b4166);
            t.wfTop = Colour (0xffdfe2ea); t.wfBottom = Colour (0xffcdd1dc); t.grid = Colour (0x14000000);
            t.waveA1 = Colour (0xff3b4166); t.waveA2 = Colour (0xff4f6bd8);
            t.waveB1 = Colour (0xff2f9e6e); t.waveB2 = Colour (0xff4f6bd8); t.flare = Colour (0xff4f6bd8);
            t.cut = 10.0f; t.radius = 14.0f; t.pillRound = 1.0f; t.fx = 7; t.waveStyle = 1; t.logoStyle = 1;
            break;

        case 6: // CRIMSON: negro y rojo, perillas con pinchos
            t.name = "Crimson"; t.title = "RIFT"; t.subtitle = "REVERSE SPACE ENGINE";
            t.italicTitle = true; t.spikes = true;
            t.bgTop = Colour (0xff0e0406); t.bgBottom = Colour (0xff050203);
            t.glowA = Colour (0xffdc2626); t.glowB = Colour (0xff7f1d1d);
            t.accent = Colour (0xffef4444); t.accent2 = Colour (0xfffb7185); t.accent3 = Colour (0xffff8a5c);
            t.good = Colour (0xfffbbf24);
            knobs (Colour (0xffef4444), Colour (0xfffb7185), Colour (0xffff8a5c), Colour (0xffef4444),
                   Colour (0xfffbbf24), Colour (0xfffb7185), Colour (0xffff8a5c));
            t.text = Colour (0xfffff0f0); t.textDim = Colour (0xffa38080);
            t.btnTop = Colour (0xff2a1214); t.btnBot = Colour (0xff170a0b); t.popupBg = Colour (0xff170a0b);
            t.edgeA = Colour (0xffef4444); t.edgeB = Colour (0xff7f1d1d);
            t.wfTop = Colour (0xff120608); t.wfBottom = Colour (0xff060203); t.grid = Colour (0x0fffffff);
            t.waveA1 = Colour (0xff991b1b); t.waveA2 = Colour (0xffff7a7a);
            t.waveB1 = Colour (0xffffb4a8); t.waveB2 = Colour (0xffff8a5c); t.flare = Colour (0xffffd6d0);
            t.cut = 8.0f; t.radius = 10.0f; t.pillRound = 0.5f; t.fx = 6; t.waveStyle = 0; t.logoStyle = 2;
            break;
    }

    t.style = juce::jlimit (0, 6, index);
    return t;
}

juce::Path makePanelPath (juce::Rectangle<float> r, float cut, float radius)
{
    juce::Path p;

    if (cut > 0.5f)
    {
        const float x = r.getX(), y = r.getY(), rt = r.getRight(), b = r.getBottom();
        p.startNewSubPath (x + cut, y);
        p.lineTo (rt - cut, y);
        p.lineTo (rt, y + cut);
        p.lineTo (rt, b - cut);
        p.lineTo (rt - cut, b);
        p.lineTo (x + cut, b);
        p.lineTo (x, b - cut);
        p.lineTo (x, y + cut);
        p.closeSubPath();
        return p.createPathWithRoundedCorners (2.0f);
    }

    p.addRoundedRectangle (r, radius);
    return p;
}

// ==================================================================
// LookAndFeel
// ==================================================================
ReverseLookAndFeel::ReverseLookAndFeel()
{
    setTheme (getTheme (0));
}

void ReverseLookAndFeel::setTheme (const Theme& t)
{
    theme = t;

    setColour (juce::TextButton::buttonColourId,   t.btnTop);
    setColour (juce::TextButton::buttonOnColourId, t.accent);
    setColour (juce::TextButton::textColourOffId,  t.text);
    setColour (juce::TextButton::textColourOnId,   juce::Colours::white);

    setColour (juce::ComboBox::textColourId,       t.text);
    setColour (juce::ComboBox::arrowColourId,      t.accent);

    setColour (juce::PopupMenu::backgroundColourId,            t.popupBg);
    setColour (juce::PopupMenu::textColourId,                  juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, t.accent);
    setColour (juce::PopupMenu::highlightedTextColourId,       onColour (t.accent));

    setColour (juce::Slider::textBoxTextColourId,       t.text);
    setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);

    setColour (juce::Label::textColourId, t.textDim);

    setColour (juce::TooltipWindow::backgroundColourId, t.popupBg);
    setColour (juce::TooltipWindow::textColourId,       juce::Colours::white);
    setColour (juce::TooltipWindow::outlineColourId,    t.accent.withAlpha (0.6f));
}

static float animProp (const juce::Component& c, const char* key, float def)
{
    return (float) c.getProperties().getWithDefault (key, def);
}

void ReverseLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (6.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
    const bool hot = slider.isMouseOverOrDragging();
    const float hv = animProp (slider, "h", hot ? 1.0f : 0.0f);      // brillo suave al pasar el mouse
    const float rip = animProp (slider, "r", 0.0f);                  // onda al cambiar el valor (presets, automatizacion)

    const float arcThickness = 5.0f;
    const float arcRadius = radius - arcThickness - 3.0f;

    // Marcas alrededor del arco
    {
        const int ticks = 25;
        for (int i = 0; i < ticks; ++i)
        {
            const float a = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * (float) i / (float) (ticks - 1);
            const float r1 = radius - 1.0f, r2 = radius - (i % 6 == 0 ? 5.0f : 3.0f);
            const bool lit = ((float) i / (float) (ticks - 1)) <= sliderPos + 0.001f;
            g.setColour (lit ? accent.withAlpha (0.8f) : theme.text.withAlpha (0.16f));
            g.drawLine (centre.x + std::sin (a) * r1, centre.y - std::cos (a) * r1,
                        centre.x + std::sin (a) * r2, centre.y - std::cos (a) * r2, 1.0f);
        }
    }

    // Pista de fondo
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (theme.track);
    g.strokePath (track, juce::PathStrokeType (arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Arco del valor con brillo
    if (sliderPos > 0.002f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);

        if (! theme.light)
        {
            for (int i = 3; i >= 1; --i)
            {
                g.setColour (accent.withAlpha (0.07f * (float) (4 - i) * (1.0f + 0.9f * hv + 0.8f * rip)));
                g.strokePath (value, juce::PathStrokeType (arcThickness + (float) i * 3.0f,
                                                           juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
        }

        g.setColour (accent);
        g.strokePath (value, juce::PathStrokeType (arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // punta brillante
        const float tx = centre.x + std::sin (angle) * arcRadius, ty = centre.y - std::cos (angle) * arcRadius;
        g.setColour (juce::Colours::white.withAlpha (0.95f));
        g.fillEllipse (tx - 2.2f, ty - 2.2f, 4.4f, 4.4f);
    }

    // Cuerpo metalico
    const float bodyR = arcRadius - 8.0f;

    if (theme.spikes)
    {
        juce::Path spikes;
        const int n = 22;
        for (int i = 0; i < n; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / (float) n;
            const float a1 = a - 0.09f, a2 = a + 0.09f;
            spikes.addTriangle (centre.x + std::sin (a1) * bodyR, centre.y - std::cos (a1) * bodyR,
                                centre.x + std::sin (a2) * bodyR, centre.y - std::cos (a2) * bodyR,
                                centre.x + std::sin (a) * (bodyR + 6.0f), centre.y - std::cos (a) * (bodyR + 6.0f));
        }
        g.setColour (juce::Colour (0xff1b1214));
        g.fillPath (spikes);
        g.setColour (accent.withAlpha (0.7f));
        g.strokePath (spikes, juce::PathStrokeType (0.8f));
    }

    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (centre.x - bodyR - 1.0f, centre.y - bodyR + 3.0f, bodyR * 2.0f + 2.0f, bodyR * 2.0f + 2.0f);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4862), centre.x - bodyR * 0.4f, centre.y - bodyR,
                                             juce::Colour (0xff14131e), centre.x + bodyR * 0.3f, centre.y + bodyR, false));
    g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2b293f), centre.x, centre.y - bodyR * 0.7f,
                                             juce::Colour (0xff12111b), centre.x, centre.y + bodyR * 0.7f, false));
    const float inner = bodyR * 0.82f;
    g.fillEllipse (centre.x - inner, centre.y - inner, inner * 2.0f, inner * 2.0f);

    g.setColour (juce::Colours::white.withAlpha (0.12f).interpolatedWith (accent.withAlpha (0.85f), hv));
    g.drawEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f + 0.6f * hv);

    // Onda de color que se expande cuando el valor cambia solo (preset, automatizacion)
    if (animLevel > 0 && rip > 0.01f && ! theme.light)
    {
        const float rr = bodyR + (1.0f - rip) * 11.0f;
        g.setColour (accent.withAlpha (0.55f * rip));
        g.drawEllipse (centre.x - rr, centre.y - rr, rr * 2.0f, rr * 2.0f, 1.6f);
    }

    // Luces y parpadeos propios de cada theme
    if (animLevel >= 2 && (! theme.light || theme.style == 5))
    {
        const float T = animTime;
        const float tipx = centre.x + std::sin (angle) * arcRadius, tipy = centre.y - std::cos (angle) * arcRadius;
        auto halo = [&] (float px, float py, float r, juce::Colour c, float al)
        {
            g.setGradientFill (juce::ColourGradient (c.withAlpha (juce::jlimit (0.0f, 1.0f, al)), px, py, c.withAlpha (0.0f), px + r, py, true));
            g.fillEllipse (px - r, py - r, r * 2.0f, r * 2.0f);
        };
        auto spark = [&] (float px, float py, float r, juce::Colour c, float al)
        {
            g.setColour (c.withAlpha (juce::jlimit (0.0f, 1.0f, al)));
            g.drawLine (px - r, py, px + r, py, 1.0f);
            g.drawLine (px, py - r, px, py + r, 1.0f);
            g.fillEllipse (px - 1.2f, py - 1.2f, 2.4f, 2.4f);
        };
        const float sp = sliderPos > 0.002f ? 1.0f : 0.0f;

        switch (theme.style)
        {
            case 0: // RIFT: la punta respira como una estrella
                halo (tipx, tipy, 9.0f, accent, sp * (0.30f + 0.30f * std::sin (T * 2.4f + (float) x * 0.05f)));
                break;
            case 1: // Orbit: una pequena luna gira alrededor de la perilla
            {
                const float oa = T * 1.1f + (float) x * 0.03f;
                const float orr = bodyR + 4.5f, ox = centre.x + std::cos (oa) * orr, oy = centre.y + std::sin (oa) * orr * 0.55f;
                halo (ox, oy, 7.0f, theme.accent2, 0.5f);
                g.setColour (juce::Colours::white.withAlpha (0.9f));
                g.fillEllipse (ox - 1.6f, oy - 1.6f, 3.2f, 3.2f);
                break;
            }
            case 2: // Carbon: destello metalico que cruza el borde de vez en cuando
            {
                const float ph = std::fmod (T * 0.35f + (float) x * 0.013f, 1.0f);
                if (ph < 0.22f)
                {
                    const float a = juce::MathConstants<float>::pi * 1.25f + ph / 0.22f * juce::MathConstants<float>::pi * 0.9f;
                    spark (centre.x + std::cos (a) * bodyR, centre.y + std::sin (a) * bodyR, 4.0f, juce::Colours::white, std::sin (ph / 0.22f * 3.14159f));
                }
                break;
            }
            case 3: // Toxic: aro radiactivo que pulsa
            {
                const float pu = 0.5f + 0.5f * std::sin (T * 3.2f + (float) y * 0.04f);
                g.setColour (accent.withAlpha (0.10f + 0.40f * pu));
                g.drawEllipse (centre.x - bodyR - 2.0f, centre.y - bodyR - 2.0f, (bodyR + 2.0f) * 2.0f, (bodyR + 2.0f) * 2.0f, 1.4f);
                halo (tipx, tipy, 8.0f, accent, sp * (0.25f + 0.45f * pu));
                break;
            }
            case 4: // Crystal: chispa de cristal en un punto distinto cada vez
            {
                const float cyc = T * 0.45f + (float) x * 0.021f;
                const float ph = cyc - std::floor (cyc);
                const float idx = std::floor (cyc);
                const float a = std::fmod (idx * 2.399f, 6.2832f);
                spark (centre.x + std::cos (a) * bodyR * 0.92f, centre.y + std::sin (a) * bodyR * 0.92f,
                       2.0f + 4.0f * std::sin (ph * 3.14159f), juce::Colours::white, std::sin (ph * 3.14159f));
                halo (tipx, tipy, 8.0f, theme.accent3, sp * (0.22f + 0.16f * std::sin (T * 1.6f)));
                break;
            }
            case 5: // Frost: brillo helado lento y destello suave
            {
                const float pu = 0.5f + 0.5f * std::sin (T * 1.3f + (float) x * 0.04f);
                halo (tipx, tipy, 8.0f, theme.accent3, sp * (0.18f + 0.30f * pu));
                const float ph = std::fmod (T * 0.3f + (float) y * 0.011f, 1.0f);
                if (ph < 0.2f)
                    spark (centre.x + std::cos (ph * 9.0f) * bodyR * 0.9f, centre.y - bodyR * 0.8f + ph * 12.0f, 3.5f, theme.accent3, std::sin (ph / 0.2f * 3.14159f) * 0.9f);
                break;
            }
            case 6: // Crimson: luz de llama que parpadea de forma irregular
            {
                const float fl = 0.5f + 0.25f * std::sin (T * 11.0f + (float) x) + 0.15f * std::sin (T * 17.3f + 1.7f * (float) y) + 0.10f * std::sin (T * 29.0f);
                halo (tipx, tipy, 10.0f, juce::Colour (0xffff7a2a), sp * fl * 0.7f);
                g.setColour (accent.withAlpha (0.08f + 0.22f * fl));
                g.drawEllipse (centre.x - bodyR - 1.5f, centre.y - bodyR - 1.5f, (bodyR + 1.5f) * 2.0f, (bodyR + 1.5f) * 2.0f, 1.2f);
                break;
            }
            default: break;
        }
    }

    // Valor dentro de la perilla
    g.setColour (hot ? juce::Colours::white : theme.knobText);
    g.setFont (rvfont::make (juce::jlimit (11.0f, 15.0f, bodyR * 0.36f), true));
    g.drawText (slider.getTextFromValue (slider.getValue()),
                juce::Rectangle<float> (centre.x - inner, centre.y - 10.0f, inner * 2.0f, 20.0f),
                juce::Justification::centred);

    // Indicador sobre el borde
    juce::Path pointer;
    pointer.addRoundedRectangle (-1.6f, -bodyR + 2.0f, 3.2f, 6.0f, 1.6f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (accent);
    g.fillPath (pointer);
}

void ReverseLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float minSliderPos, float maxSliderPos,
                                           juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style == juce::Slider::LinearBar)
    {
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (0.5f);
        const float r = b.getHeight() * 0.5f * theme.pillRound;

        g.setGradientFill (juce::ColourGradient (theme.btnTop, b.getX(), b.getY(), theme.btnBot, b.getX(), b.getBottom(), false));
        g.fillRoundedRectangle (b, juce::jmax (3.0f, r));

        {
            juce::Graphics::ScopedSaveState s (g);
            juce::Path clip;
            clip.addRoundedRectangle (b, juce::jmax (3.0f, r));
            g.reduceClipRegion (clip, {});

            auto fill = b.withRight (juce::jlimit (b.getX(), b.getRight(), sliderPos));
            g.setGradientFill (juce::ColourGradient (theme.accent.withAlpha (0.5f), b.getX(), 0.0f,
                                                     theme.accent2.withAlpha (0.5f), b.getRight(), 0.0f, false));
            g.fillRect (fill);
        }

        g.setColour (theme.text.withAlpha (0.15f));
        g.drawRoundedRectangle (b, juce::jmax (3.0f, r), 1.0f);
        return;
    }

    LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
}

// Punto situado a una distancia d (0..1 del perimetro) sobre el contorno de un rectangulo redondeado
static juce::Point<float> pointOnRoundRect (juce::Rectangle<float> b, float r, float d01)
{
    const float pi = juce::MathConstants<float>::pi;
    r = juce::jmin (r, b.getWidth() * 0.5f, b.getHeight() * 0.5f);
    const float sw = b.getWidth() - 2.0f * r, sh = b.getHeight() - 2.0f * r, arc = pi * 0.5f * r;
    const float total = 2.0f * sw + 2.0f * sh + 4.0f * arc;
    float d = (d01 - std::floor (d01)) * total;

    auto arcPt = [&] (float cx, float cy, float a0, float t) { const float a = a0 + t * pi * 0.5f; return juce::Point<float> (cx + std::cos (a) * r, cy + std::sin (a) * r); };

    if (d < sw)  return { b.getX() + r + d, b.getY() };                                   d -= sw;
    if (d < arc) return arcPt (b.getRight() - r, b.getY() + r, -pi * 0.5f, d / arc);      d -= arc;
    if (d < sh)  return { b.getRight(), b.getY() + r + d };                               d -= sh;
    if (d < arc) return arcPt (b.getRight() - r, b.getBottom() - r, 0.0f, d / arc);       d -= arc;
    if (d < sw)  return { b.getRight() - r - d, b.getBottom() };                          d -= sw;
    if (d < arc) return arcPt (b.getX() + r, b.getBottom() - r, pi * 0.5f, d / arc);      d -= arc;
    if (d < sh)  return { b.getX(), b.getBottom() - r - d };                              d -= sh;
    return arcPt (b.getX() + r, b.getY() + r, pi, d / arc);
}

void ReverseLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                               bool highlighted, bool down)
{
    auto b = button.getLocalBounds().toFloat().reduced (3.0f);
    const float r = juce::jmax (4.0f, b.getHeight() * 0.5f * theme.pillRound);
    const float a = animProp (button, "a", button.getToggleState() ? 1.0f : 0.0f);      // 0 = apagado, 1 = encendido (suave)
    const float hv = animProp (button, "h", highlighted ? 1.0f : 0.0f);                 // mouse encima (suave)
    const auto accent = button.findColour (juce::TextButton::buttonOnColourId);

    // Aspecto apagado (siempre debajo)
    g.setGradientFill (juce::ColourGradient (theme.btnTop, b.getX(), b.getY(), theme.btnBot, b.getX(), b.getBottom(), false));
    g.fillRoundedRectangle (b, r);

    if (hv > 0.01f)
    {
        g.setColour (theme.text.withAlpha (0.07f * hv * (1.0f - a)));
        g.fillRoundedRectangle (b, r);
    }

    g.setColour (theme.text.withAlpha (0.16f + 0.16f * hv));
    g.drawRoundedRectangle (b, r, 1.0f);

    // Aspecto encendido, que aparece poco a poco
    if (a > 0.01f)
    {
        const float pulse = button.getComponentID() == "capture"
                                ? 0.65f + 0.35f * std::sin ((float) juce::Time::getMillisecondCounter() * 0.008f)
                                : 1.0f;

        if (! theme.light)
        {
            for (int i = 3; i >= 1; --i)
            {
                g.setColour (accent.withAlpha (0.07f * (float) (4 - i) * pulse * a * (1.0f + 0.5f * hv)));
                g.fillRoundedRectangle (b.expanded ((float) i), r + (float) i);
            }
        }

        g.setGradientFill (juce::ColourGradient (accent.brighter (0.25f).withMultipliedAlpha (a), b.getX(), b.getY(),
                                                 accent.darker (0.35f).withMultipliedAlpha (a), b.getX(), b.getBottom(), false));
        g.fillRoundedRectangle (b, r);
        g.setColour (juce::Colours::white.withAlpha (0.25f * a));
        g.drawRoundedRectangle (b, r, 1.0f);
    }

    // Luz en el contorno: aro suave (Ligera) y ademas un punto que recorre el borde (Total)
    if (animLevel >= 1 && (a > 0.5f || hv > 0.05f) && b.getHeight() < 60.0f)
    {
        const float glowAmt = juce::jmax (a * 0.55f, hv * 0.7f);
        const auto ring = theme.light ? theme.accent : accent.brighter (0.4f);
        g.setColour (ring.withAlpha (0.55f * glowAmt));
        g.drawRoundedRectangle (b.expanded (1.5f), r + 1.5f, 1.4f);

        if (animLevel >= 2)
        {
            const float speed = a > 0.5f ? 0.30f : 0.45f;
            const float base = animTime * speed + (float) (button.getX() * 7 + button.getY() * 13) * 0.0023f;

            const float T = animTime;
            const float amt = juce::jmin (1.0f, glowAmt * 1.5f);
            float pos = base;
            if (theme.style == 3) pos = std::floor (base * 36.0f) / 36.0f;                // Toxic: salta como una senal con glitch
            if (theme.style == 2) pos = base * 1.7f;                                       // Carbon: rapido y seco
            const auto p = pointOnRoundRect (b, r, pos);
            auto glow = [&] (juce::Colour c, float rad, float al) { g.setColour (c.withAlpha (juce::jlimit (0.0f, 1.0f, al * amt))); g.fillEllipse (p.x - rad, p.y - rad, rad * 2.0f, rad * 2.0f); };

            switch (theme.style)
            {
                case 1: // Orbit: luna con halo amplio
                    glow (theme.accent2, 7.0f, 0.22f); glow (theme.accent2, 4.0f, 0.4f);
                    g.setColour (juce::Colour (0xfff1e8ff).withAlpha (amt)); g.fillEllipse (p.x - 2.3f, p.y - 2.3f, 4.6f, 4.6f);
                    break;
                case 2: // Carbon: chispa cuadrada
                {
                    juce::Path d; d.addRectangle (-2.2f, -2.2f, 4.4f, 4.4f);
                    d.applyTransform (juce::AffineTransform::rotation (0.785f).translated (p.x, p.y));
                    glow (juce::Colours::white, 4.5f, 0.18f);
                    g.setColour (juce::Colours::white.withAlpha (amt)); g.fillPath (d);
                    break;
                }
                case 3: // Toxic: punto verde que late
                {
                    const float pu = 0.6f + 0.4f * std::sin (T * 9.0f);
                    glow (theme.accent, 6.0f * pu + 2.0f, 0.3f); glow (theme.accent.brighter (0.5f), 2.8f * pu + 0.8f, 1.0f);
                    break;
                }
                case 4: // Crystal: estrella de cuatro puntas
                {
                    const float sz = 4.5f + 1.5f * std::sin (T * 5.0f);
                    glow (theme.accent3, 5.0f, 0.2f);
                    g.setColour (juce::Colours::white.withAlpha (amt));
                    g.drawLine (p.x - sz, p.y, p.x + sz, p.y, 1.2f); g.drawLine (p.x, p.y - sz, p.x, p.y + sz, 1.2f);
                    g.fillEllipse (p.x - 1.4f, p.y - 1.4f, 2.8f, 2.8f);
                    break;
                }
                case 5: // Frost: copo suave
                    glow (theme.accent3, 8.0f, 0.22f); glow (theme.accent3, 4.5f, 0.35f);
                    g.setColour ((theme.light ? theme.accent : juce::Colours::white).withAlpha (amt)); g.fillEllipse (p.x - 2.0f, p.y - 2.0f, 4.0f, 4.0f);
                    break;
                case 6: // Crimson: chispa de fuego que tiembla
                {
                    const float fl = 0.65f + 0.35f * std::sin (T * 31.0f) * std::sin (T * 17.0f + 1.0f);
                    glow (juce::Colour (0xffff6a1a), 7.0f * fl + 1.5f, 0.3f); glow (juce::Colour (0xffffc04a), 3.2f * fl + 0.8f, 1.0f);
                    break;
                }
                default: // Default: punto blanco limpio
                    glow (ring, 5.0f, 0.28f); glow (ring, 3.0f, 0.35f);
                    g.setColour ((theme.light ? theme.accent : juce::Colours::white).withAlpha (amt)); g.fillEllipse (p.x - 1.9f, p.y - 1.9f, 3.8f, 3.8f);
                    break;
            }
        }
    }

    if (down)
    {
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.fillRoundedRectangle (b, r);
    }
}

juce::Font ReverseLookAndFeel::getTextButtonFont (juce::TextButton& b, int)
{
    return rvfont::make (b.getHeight() > 40 ? 14.0f : 11.0f, true)
               .withExtraKerningFactor (b.getHeight() > 40 ? 0.08f : 0.04f);
}

void ReverseLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    const auto font = getTextButtonFont (button, button.getHeight());
    g.setFont (font);

    const bool on = button.getToggleState();
    const float ta = animProp (button, "a", on ? 1.0f : 0.0f);
    const auto fg = theme.text.interpolatedWith (onColour (button.findColour (juce::TextButton::buttonOnColourId)), ta)
                        .withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.5f);
    g.setColour (fg);

    auto b = button.getLocalBounds();
    const auto id = button.getComponentID();
    const auto text = button.getButtonText();

    if (id.isEmpty())
    {
        g.drawText (text, b, juce::Justification::centred);
        return;
    }

    const int iconS = 12, gap = 9;
    const int tw = font.getStringWidth (text);
    const int x0 = b.getCentreX() - (iconS + gap + tw) / 2;
    const auto icon = juce::Rectangle<float> ((float) x0, (float) b.getCentreY() - 6.0f, (float) iconS, (float) iconS);

    if (id == "capture")
    {
        g.setColour (on ? fg : theme.rec);
        if (on) g.fillRoundedRectangle (icon.reduced (1.0f), 2.0f);
        else    g.fillEllipse (icon);
    }
    else if (id == "play" || id == "preview")
    {
        g.setColour (fg);
        if (on)
        {
            g.fillRoundedRectangle (icon.reduced (1.0f), 2.0f);
        }
        else
        {
            juce::Path tri;
            tri.addTriangle (icon.getX() + 1.0f, icon.getY(), icon.getX() + 1.0f, icon.getBottom(),
                             icon.getRight(), icon.getCentreY());
            g.fillPath (tri);
        }
    }
    else if (id == "export")
    {
        g.setColour (fg);
        juce::Path arrow;
        arrow.startNewSubPath (icon.getCentreX(), icon.getY());
        arrow.lineTo (icon.getCentreX(), icon.getBottom() - 3.0f);
        arrow.startNewSubPath (icon.getX() + 2.0f, icon.getBottom() - 6.0f);
        arrow.lineTo (icon.getCentreX(), icon.getBottom() - 2.5f);
        arrow.lineTo (icon.getRight() - 2.0f, icon.getBottom() - 6.0f);
        arrow.startNewSubPath (icon.getX() + 1.0f, icon.getBottom());
        arrow.lineTo (icon.getRight() - 1.0f, icon.getBottom());
        g.strokePath (arrow, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    g.setColour (fg);
    g.drawText (text, juce::Rectangle<int> (x0 + iconS + gap, b.getY(), tw + 6, b.getHeight()),
                juce::Justification::centredLeft);
}

void ReverseLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool)
{
    auto b = button.getLocalBounds().toFloat();
    const bool on = button.getToggleState();
    const float a = animProp (button, "a", on ? 1.0f : 0.0f);
    const float hv = animProp (button, "h", highlighted ? 1.0f : 0.0f);

    const float sw = 32.0f, sh = 16.0f;
    auto sw_r = juce::Rectangle<float> (b.getX() + 1.0f, b.getCentreY() - sh * 0.5f, sw, sh);

    // Fondo apagado
    g.setGradientFill (juce::ColourGradient (theme.btnBot, sw_r.getX(), sw_r.getY(), theme.btnTop, sw_r.getX(), sw_r.getBottom(), false));
    g.fillRoundedRectangle (sw_r, sh * 0.5f);
    g.setColour (theme.text.withAlpha (0.22f + 0.18f * hv));
    g.drawRoundedRectangle (sw_r, sh * 0.5f, 1.0f);

    // Fondo encendido (aparece poco a poco)
    if (a > 0.01f)
    {
        if (! theme.light)
        {
            g.setColour (theme.accent.withAlpha (0.18f * a));
            g.fillRoundedRectangle (sw_r.expanded (2.5f), sh * 0.5f + 2.5f);
        }
        g.setGradientFill (juce::ColourGradient (theme.accent.withMultipliedAlpha (a), sw_r.getX(), 0.0f,
                                                 theme.accent3.withMultipliedAlpha (a), sw_r.getRight(), 0.0f, false));
        g.fillRoundedRectangle (sw_r, sh * 0.5f);
    }

    // La bolita se desliza
    const float kd = sh - 5.0f;
    const float kx0 = sw_r.getX() + 2.5f, kx1 = sw_r.getRight() - kd - 2.5f;
    const float e = a * a * (3.0f - 2.0f * a);
    g.setColour (theme.textDim.interpolatedWith (juce::Colours::white, a));
    g.fillEllipse (kx0 + (kx1 - kx0) * e, sw_r.getCentreY() - kd * 0.5f, kd, kd);

    g.setColour (theme.textDim.interpolatedWith (theme.text, a));
    g.setFont (rvfont::make (12.5f, false));
    g.drawText (button.getButtonText(),
                juce::Rectangle<int> ((int) (sw_r.getRight() + 9.0f), 0, button.getWidth() - (int) sw_r.getRight() - 9, button.getHeight()),
                juce::Justification::centredLeft);
}

void ReverseLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                       int, int, int, int, juce::ComboBox& box)
{
    auto b = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
    const float r = juce::jmax (4.0f, b.getHeight() * 0.5f * theme.pillRound);

    g.setGradientFill (juce::ColourGradient (theme.btnTop, b.getX(), b.getY(), theme.btnBot, b.getX(), b.getBottom(), false));
    g.fillRoundedRectangle (b, r);

    g.setColour (theme.text.withAlpha (box.isMouseOver() || isButtonDown ? 0.34f : 0.16f));
    g.drawRoundedRectangle (b, r, 1.0f);

    const float cx = b.getRight() - 14.0f, cy = b.getCentreY();
    juce::Path arrow;
    arrow.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour (theme.accent);
    g.fillPath (arrow);
}

juce::TextLayout ReverseLookAndFeel::makeTipLayout (const juce::String& text) const
{
    juce::AttributedString s;
    s.setJustification (juce::Justification::topLeft);
    s.setWordWrap (juce::AttributedString::byWord);
    s.setLineSpacing (4.5f);

    const bool onLight = theme.popupBg.getBrightness() > 0.55f;   // el globo puede ser oscuro aunque el theme sea claro
    const int colon = text.indexOfChar (':');

    if (colon > 0)
    {
        s.append (text.substring (0, colon).toUpperCase() + "\n",
                  rvfont::make (13.0f, true).withExtraKerningFactor (0.1f),
                  onLight ? theme.accent.darker (0.3f) : theme.accent2.brighter (0.4f));
        s.append (text.substring (colon + 1).trim(), rvfont::make (15.0f, false),
                  onLight ? juce::Colours::black.withAlpha (0.92f) : juce::Colours::white.withAlpha (0.97f));
    }
    else
    {
        s.append (text, rvfont::make (15.0f, false),
                  onLight ? juce::Colours::black.withAlpha (0.92f) : juce::Colours::white.withAlpha (0.97f));
    }

    juce::TextLayout layout;
    layout.createLayout (s, 320.0f);
    return layout;
}

juce::Rectangle<int> ReverseLookAndFeel::getTooltipBounds (const juce::String& tipText, juce::Point<int> pos,
                                                           juce::Rectangle<int> parentArea)
{
    const auto layout = makeTipLayout (tipText);
    const int w = (int) std::ceil (layout.getWidth()) + 30;
    const int h = (int) std::ceil (layout.getHeight()) + 22;

    const int x = pos.x > parentArea.getCentreX() ? pos.x - w - 10 : pos.x + 22;
    const int y = pos.y > parentArea.getCentreY() ? pos.y - h - 8  : pos.y + 20;

    return juce::Rectangle<int> (x, y, w, h).constrainedWithin (parentArea);
}

void ReverseLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int width, int height)
{
    auto b = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (1.0f);
    auto path = makePanelPath (b, theme.cut * 0.5f, 9.0f);

    g.setColour (theme.popupBg.withAlpha (0.98f));
    g.fillPath (path);

    g.setGradientFill (juce::ColourGradient (theme.edgeA.withAlpha (0.9f), b.getX(), b.getY(),
                                             theme.edgeB.withAlpha (0.9f), b.getRight(), b.getBottom(), false));
    g.strokePath (path, juce::PathStrokeType (1.3f));

    // barrita de color a la izquierda
    g.setColour (theme.accent);
    g.fillRoundedRectangle (b.getX() + 7.0f, b.getY() + 9.0f, 3.0f, b.getHeight() - 18.0f, 1.5f);

    makeTipLayout (text).draw (g, juce::Rectangle<float> (b.getX() + 17.0f, b.getY() + 10.0f,
                                                         b.getWidth() - 24.0f, b.getHeight() - 16.0f));
}

juce::Label* ReverseLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (slider);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::textColourId, theme.text);
    l->setColour (juce::Label::outlineWhenEditingColourId, theme.accent);
    l->setFont (rvfont::make (13.0f, true));
    return l;
}

juce::Font ReverseLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return rvfont::make (12.5f, true);
}

// ==================================================================
// Zona de arrastre
// ==================================================================
void DragZone::paint (juce::Graphics& g)
{
    if (theme == nullptr)
        return;

    const auto& t = *theme;
    auto b = getLocalBounds().toFloat().reduced (3.0f);
    const float r = juce::jmax (4.0f, b.getHeight() * 0.5f * t.pillRound);
    const float a = ready ? 1.0f : 0.45f;

    const auto nowMs = juce::Time::getMillisecondCounter();
    const bool flashing = ready && nowMs < flashUntil;
    const float breathe = 0.75f + 0.25f * std::sin ((float) nowMs * (flashing ? 0.012f : 0.004f));

    if (flashing)
    {
        // Resultado nuevo: halo mas fuerte (tambien en temas claros) para guiar el arrastre
        for (int i = 6; i >= 1; --i)
        {
            g.setColour (t.accent2.withAlpha (0.09f * (float) (7 - i) * breathe));
            g.fillRoundedRectangle (b.expanded ((float) i * 1.1f), r + (float) i);
        }
    }
    else if (ready && ! t.light)
    {
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (t.accent2.withAlpha ((over ? 0.09f : 0.05f) * (float) (5 - i) * breathe));
            g.fillRoundedRectangle (b.expanded ((float) i * 0.8f), r + (float) i);
        }
    }

    g.setGradientFill (juce::ColourGradient (t.accent.withAlpha (a), b.getX(), 0.0f,
                                             t.accent2.withAlpha (a), b.getRight(), 0.0f, false));
    g.fillRoundedRectangle (b, r);

    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.22f), 0.0f, b.getY(),
                                             juce::Colours::transparentWhite, 0.0f, b.getCentreY(), false));
    g.fillRoundedRectangle (b.withHeight (b.getHeight() * 0.5f), r);

    g.setColour (juce::Colours::white.withAlpha (over ? 0.6f : 0.3f));
    g.drawRoundedRectangle (b, r, 1.0f);

    const auto fg = onColour (t.accent.interpolatedWith (t.accent2, 0.5f)).withAlpha (ready ? 1.0f : 0.7f);
    g.setColour (fg);
    g.setFont (rvfont::make (14.0f, true).withExtraKerningFactor (0.08f));
    g.drawText (tr (flashing ? "READY - DRAG TO DAW" : "DRAG TO DAW"), getLocalBounds().withTrimmedLeft (22), juce::Justification::centred);

    const float dx = b.getX() + 24.0f, dy = b.getCentreY();
    for (int cx = 0; cx < 2; ++cx)
        for (int cy = -1; cy <= 1; ++cy)
            g.fillEllipse (dx + (float) cx * 6.0f - 1.5f, dy + (float) cy * 6.0f - 1.5f, 3.0f, 3.0f);
}

// ==================================================================
// Forma de onda
// ==================================================================

// Efecto animado propio de cada theme sobre la onda (solo en Total). Vive en una capa transparente
// encima de la onda para no tener que redibujar la onda entera en cada cuadro.
void WaveformView::drawFx (juce::Graphics& g)
{
    if (theme == nullptr || peaks.empty() || animLevel < 2 || ! animated)
        return;

    const auto& t = *theme;
    auto b = getLocalBounds().toFloat();
    auto area = b.reduced (20.0f, 30.0f);
    const float midY = area.getCentreY();
    const int n = (int) peaks.size();
    const float step = area.getWidth() / (float) n;
    const float markX = area.getX() + dryStart * area.getWidth();
    const float halfH = area.getHeight() * 0.5f;
    auto heightAt = [&] (int i) { return juce::jmax (1.2f, peaks[(size_t) i] * halfH); };

        // Efecto animado propio de cada theme sobre la onda (solo en Total)
        {
            const float T = animTime;
            const float aw = area.getWidth();
            auto fr = [] (float v) { return v - std::floor (v); };
            const float pi = juce::MathConstants<float>::pi;
            juce::Graphics::ScopedSaveState ovState (g);
            g.reduceClipRegion (area.toNearestInt().expanded (0, 6));

            switch (t.style)
            {
                case 0: // Default: pulso de luz que cruza la onda
                {
                    const float x = area.getX() + fr (T * 0.22f) * aw;
                    g.setGradientFill (juce::ColourGradient (t.accent3.withAlpha (0.0f), x - 60.0f, 0.0f, t.accent3.withAlpha (0.28f), x, 0.0f, false));
                    g.fillRect (x - 60.0f, area.getY(), 60.0f, area.getHeight());
                    g.setColour (juce::Colours::white.withAlpha (0.5f));
                    g.fillRect (x - 0.75f, area.getY(), 1.5f, area.getHeight());
                    break;
                }
                case 1: // Orbit: ondas circulares que nacen en el punto de impacto
                    for (int k = 0; k < 3; ++k)
                    {
                        const float ph = fr (T * 0.28f + (float) k / 3.0f);
                        const float rx = 18.0f + ph * 190.0f;
                        g.setColour (t.accent2.withAlpha (0.55f * (1.0f - ph) * (1.0f - ph)));
                        g.drawEllipse (markX - rx, midY - rx * 0.45f, rx * 2.0f, rx * 0.9f, 1.3f);
                    }
                    break;
                case 2: // Carbon: reflejo metalico diagonal que barre la onda
                {
                    const float ph = fr (T * 0.17f) * 1.5f;
                    if (ph < 1.0f)
                    {
                        const float x = area.getX() - 80.0f + ph * (aw + 160.0f);
                        juce::Path band;
                        band.addQuadrilateral (x, area.getY(), x + 34.0f, area.getY(), x + 4.0f, area.getBottom(), x - 30.0f, area.getBottom());
                        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.0f), x - 20.0f, 0.0f,
                                                                 juce::Colours::white.withAlpha (0.26f), x + 14.0f, 0.0f, false));
                        g.fillPath (band);
                    }
                    break;
                }
                case 3: // Toxic: radar que barre de lado a lado
                {
                    const float p = std::abs (fr (T * 0.25f) * 2.0f - 1.0f);
                    const float x = area.getX() + p * aw;
                    const float dir = (fr (T * 0.25f) < 0.5f) ? -1.0f : 1.0f;
                    g.setGradientFill (juce::ColourGradient (t.accent.withAlpha (0.0f), x + dir * 70.0f, 0.0f, t.accent.withAlpha (0.30f), x, 0.0f, false));
                    g.fillRect (juce::jmin (x, x + dir * 70.0f), area.getY(), 70.0f, area.getHeight());
                    g.setColour (t.accent.brighter (0.4f).withAlpha (0.85f));
                    g.fillRect (x - 0.8f, area.getY(), 1.6f, area.getHeight());
                    break;
                }
                case 4: // Crystal: chispas de cristal sobre los picos de la onda
                    for (int k = 0; k < 7; ++k)
                    {
                        const float ph = fr (T * 0.4f + (float) k * 0.37f);
                        const int i = (int) (fr ((float) k * 0.6180339f + std::floor (T * 0.4f + (float) k * 0.37f) * 0.7548f) * (float) (n - 1));
                        const float x = area.getX() + ((float) i + 0.5f) * step, y = midY - heightAt (i) * (k % 2 ? 1.0f : -1.0f);
                        const float sz = 7.0f * std::sin (ph * pi);
                        g.setColour (juce::Colours::white.withAlpha (0.9f * std::sin (ph * pi)));
                        g.drawLine (x - sz, y, x + sz, y, 1.0f);
                        g.drawLine (x, y - sz, x, y + sz, 1.0f);
                        g.fillEllipse (x - 1.3f, y - 1.3f, 2.6f, 2.6f);
                    }
                    break;
                case 5: // Frost: brillo helado lento que se desliza
                {
                    const float x = area.getX() + fr (T * 0.08f) * (aw + 200.0f) - 100.0f;
                    g.setGradientFill (juce::ColourGradient (t.accent3.withAlpha (0.0f), x - 100.0f, 0.0f, t.accent3.withAlpha (0.18f), x, 0.0f, false));
                    g.fillRect (x - 100.0f, area.getY(), 100.0f, area.getHeight());
                    g.setGradientFill (juce::ColourGradient (t.accent3.withAlpha (0.18f), x, 0.0f, t.accent3.withAlpha (0.0f), x + 100.0f, 0.0f, false));
                    g.fillRect (x, area.getY(), 100.0f, area.getHeight());
                    break;
                }
                case 6: // Crimson: la zona de impacto arde y lanza brasas
                {
                    const float fl = 0.55f + 0.25f * std::sin (T * 13.0f) + 0.2f * std::sin (T * 21.7f + 1.3f);
                    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff8a2a).withAlpha (0.38f * fl), markX, midY,
                                                             juce::Colour (0xffff8a2a).withAlpha (0.0f), markX + 90.0f, midY, true));
                    g.fillEllipse (markX - 90.0f, midY - 90.0f, 180.0f, 180.0f);
                    for (int k = 0; k < 9; ++k)
                    {
                        const float ph = fr (T * 0.55f + (float) k * 0.113f);
                        const float x = markX - 60.0f + (float) k * 14.0f + std::sin (T * 3.0f + (float) k) * 6.0f;
                        const float y = midY + 6.0f - ph * 90.0f;
                        g.setColour (juce::Colour (0xffffc04a).withAlpha (0.9f * (1.0f - ph)));
                        g.fillEllipse (x - 1.5f * (1.0f - ph) - 0.6f, y - 1.5f * (1.0f - ph) - 0.6f, 3.0f * (1.0f - ph) + 1.2f, 3.0f * (1.0f - ph) + 1.2f);
                    }
                    break;
                }
                default: break;
            }
        }

}

void WaveformView::paint (juce::Graphics& g)
{
    if (theme == nullptr)
        return;

    const auto& t = *theme;
    auto b = getLocalBounds().toFloat();
    const float cut = t.cut * 0.8f;

    auto panel = makePanelPath (b.reduced (0.5f), cut, t.radius);

    g.setGradientFill (juce::ColourGradient (t.wfTop.withAlpha (0.92f), b.getX(), b.getY(),
                                             t.wfBottom.withAlpha (0.92f), b.getX(), b.getBottom(), false));
    g.fillPath (panel);

    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (panel, {});

    // Rejilla
    g.setColour (t.grid);
    const int cols = 16;
    for (int i = 1; i < cols; ++i)
        g.drawVerticalLine ((int) (b.getX() + b.getWidth() * (float) i / (float) cols), b.getY(), b.getBottom());
    g.setColour (t.grid.withMultipliedAlpha (2.0f));
    g.drawHorizontalLine ((int) b.getCentreY(), b.getX(), b.getRight());

    // Rotulo
    g.setColour (t.textDim.withAlpha (0.8f));
    g.setFont (rvfont::make (10.5f, true).withExtraKerningFactor (0.3f));
    g.drawText (tr (mode == 0 ? "REVERSE REVERB" : (mode == 1 ? "FX + REVERB TAIL" : "FX PROCESSED")), 22, 11, 200, 14, juce::Justification::centredLeft);
    drawSparkle (g, b.getRight() - 28.0f, 24.0f, 6.0f, t.accent3.withAlpha (0.7f));

    auto area = b.reduced (20.0f, 30.0f);
    const float midY = area.getCentreY();
    const float halfH = area.getHeight() * 0.5f;

    if (peaks.empty())
    {
        const int bars = 96;
        const float step = area.getWidth() / (float) bars;
        for (int i = 0; i < bars; ++i)
        {
            const float tt = (float) i / (float) (bars - 1);
            const float wob = 0.75f + 0.25f * std::sin ((float) i * 0.9f);
            const float h = juce::jmax (1.5f, std::pow (tt, 2.4f) * wob * halfH * 0.85f);
            g.setColour (t.waveA1.interpolatedWith (t.waveA2, tt).withAlpha (0.12f + 0.14f * tt));
            g.fillRoundedRectangle (area.getX() + (float) i * step, midY - h, juce::jmax (1.0f, step - 1.5f), h * 2.0f, 1.2f);
        }

        if (capState != 0)
        {
            // Esperando / grabando: anillo grande que respira (como un "punto de escucha")
            const double ms = (double) juce::Time::getMillisecondCounter();
            const float pulse = 0.5f + 0.5f * (float) std::sin (ms * (capState == 2 ? 0.010 : 0.004));
            const float cx = b.getCentreX(), cy = b.getCentreY() - 10.0f;
            const float r0 = juce::jmin (34.0f, b.getHeight() * 0.22f);
            const float r = r0 * (1.0f + (capState == 2 ? 0.18f * capLevel : 0.06f * pulse));
            const auto ringCol = capState == 2 ? juce::Colour (0xffff5a6a) : t.accent;

            g.setColour (t.wfTop.withAlpha (0.55f));
            g.fillRect (b);
            for (int k = 5; k >= 1; --k)
            {
                g.setColour (ringCol.withAlpha (0.05f * (float) (6 - k) * (0.6f + 0.4f * pulse)));
                g.drawEllipse (cx - r - (float) k * 3.0f, cy - r - (float) k * 3.0f, (r + (float) k * 3.0f) * 2.0f, (r + (float) k * 3.0f) * 2.0f, 3.0f);
            }
            g.setColour (ringCol.withAlpha (0.95f));
            g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 3.2f);
            if (capState == 2)
            {
                g.setColour (ringCol.withAlpha (0.25f + 0.5f * capLevel));
                g.fillEllipse (cx - r * 0.45f, cy - r * 0.45f, r * 0.9f, r * 0.9f);
            }

            g.setColour (t.text.withAlpha (0.92f));
            g.setFont (rvfont::make (13.5f, true).withExtraKerningFactor (0.1f));
            const auto title = capState == 2 ? tr ("RECORDING") + "  " + juce::String (capSeconds, 1) + " s"
                                             : tr ("WAITING FOR SOUND...");
            g.drawText (title, (int) b.getX(), (int) (cy + r + 12.0f), (int) b.getWidth(), 18, juce::Justification::centred);
            g.setColour (t.textDim.withAlpha (0.9f));
            g.setFont (rvfont::make (11.5f, false));
            g.drawText (capState == 2 ? tr ("Press STOP or stop your DAW when the part you want has played.")
                                      : tr ("Hit PLAY in your DAW. Recording starts by itself."),
                        (int) b.getX(), (int) (cy + r + 32.0f), (int) b.getWidth(), 16, juce::Justification::centred);
        }
        else
        {
            g.setColour (t.text.withAlpha (0.75f));
            g.setFont (rvfont::make (14.0f, false).withExtraKerningFactor (0.04f));
            g.drawText (tr (message), getLocalBounds(), juce::Justification::centred);
        }
    }
    else
    {
        const int n = (int) peaks.size();
        const float step = area.getWidth() / (float) n;
        const int dryIdx = juce::jlimit (0, n, (int) (dryStart * (float) n));
        const float markX = area.getX() + dryStart * area.getWidth();

        auto heightAt = [&] (int i) { return juce::jmax (1.2f, peaks[(size_t) i] * halfH); };

        auto makePath = [&] (int i0, int i1)
        {
            juce::Path p;
            if (i1 - i0 < 2)
                return p;

            for (int i = i0; i < i1; ++i)
            {
                const float x = area.getX() + ((float) i + 0.5f) * step;
                if (i == i0) p.startNewSubPath (x, midY - heightAt (i)); else p.lineTo (x, midY - heightAt (i));
            }
            for (int i = i1 - 1; i >= i0; --i)
                p.lineTo (area.getX() + ((float) i + 0.5f) * step, midY + heightAt (i));

            p.closeSubPath();
            return p.createPathWithRoundedCorners (2.5f);
        };

        auto drawSegment = [&] (int i0, int i1, Colour c1, Colour c2, float x1, float x2)
        {
            if (i1 - i0 < 2)
                return;

            if (t.waveStyle == 1)   // barras
            {
                const float bw = juce::jmax (1.4f, step * 0.55f);
                for (int i = i0; i < i1; ++i)
                {
                    const float x = area.getX() + ((float) i + 0.5f) * step;
                    const float tt = juce::jlimit (0.0f, 1.0f, (x - x1) / juce::jmax (1.0f, x2 - x1));
                    const auto c = c1.interpolatedWith (c2, tt);
                    const float h = heightAt (i);
                    if (! t.light)
                    {
                        g.setColour (c.withAlpha (0.12f));
                        g.fillRoundedRectangle (x - bw, midY - h - 2.0f, bw * 2.0f, h * 2.0f + 4.0f, bw);
                    }
                    g.setColour (c);
                    g.fillRoundedRectangle (x - bw * 0.5f, midY - h, bw, h * 2.0f, bw * 0.5f);
                }
                return;
            }

            auto p = makePath (i0, i1);
            if (p.isEmpty())
                return;

            if (t.waveStyle == 2)   // alambre
            {
                g.setGradientFill (juce::ColourGradient (c1.withAlpha (0.14f), x1, 0.0f, c2.withAlpha (0.2f), x2, 0.0f, false));
                g.fillPath (p);

                for (int k = 0; k < 3; ++k)
                {
                    auto q = p;
                    q.applyTransform (juce::AffineTransform::scale (1.0f, 1.0f - 0.28f * (float) k, 0.0f, midY));
                    g.setGradientFill (juce::ColourGradient (c1.withAlpha (0.8f - 0.2f * (float) k), x1, 0.0f,
                                                             c2.withAlpha (1.0f - 0.2f * (float) k), x2, 0.0f, false));
                    g.strokePath (q, juce::PathStrokeType (1.1f));
                }
                return;
            }

            // relleno brillante
            if (! t.light)
            {
                g.setColour (c2.withAlpha (0.10f));
                g.strokePath (p, juce::PathStrokeType (14.0f));
                g.setColour (c2.withAlpha (0.14f));
                g.strokePath (p, juce::PathStrokeType (7.0f));
            }

            g.setGradientFill (juce::ColourGradient (c1.withAlpha (0.85f), x1, 0.0f, c2.withAlpha (0.95f), x2, 0.0f, false));
            g.fillPath (p);

            g.setGradientFill (juce::ColourGradient (c1.brighter (0.5f), x1, 0.0f, c2.brighter (0.6f), x2, 0.0f, false));
            g.strokePath (p, juce::PathStrokeType (1.2f));
        };

        // Aparicion del resultado: la onda se "dibuja" de izquierda a derecha con un borde luminoso
        const float rv = juce::jlimit (0.0f, 1.0f, reveal);
        const float rvE = 1.0f - std::pow (1.0f - rv, 3.0f);
        const float revealX = area.getX() - 12.0f + (area.getWidth() + 24.0f) * rvE;
        {
        juce::Graphics::ScopedSaveState revState (g);
        if (rv < 1.0f)
            g.reduceClipRegion (juce::Rectangle<int> (0, 0, (int) revealX, getHeight()));

        drawSegment (0, dryIdx, t.waveA1, t.waveA2, area.getX(), juce::jmax (area.getX() + 1.0f, markX));
        drawSegment (dryIdx, n, t.waveB1, t.waveB2, markX, area.getRight());

        // Particulas alrededor de la envolvente
        if (t.waveStyle != 1)
        {
            juce::Random rnd (11);
            for (int k = 0; k < 110; ++k)
            {
                const int i = rnd.nextInt (juce::jmax (1, n));
                const float x = area.getX() + ((float) i + rnd.nextFloat()) * step;
                const float off = (rnd.nextFloat() * 1.1f + 0.15f) * heightAt (i) * (rnd.nextBool() ? 1.0f : -1.0f);
                const float s = 0.8f + rnd.nextFloat() * 1.6f;
                g.setColour ((i < dryIdx ? t.waveA2 : t.waveB2).withAlpha (0.25f + rnd.nextFloat() * 0.6f));
                g.fillEllipse (x - s * 0.5f, midY + off - s * 0.5f, s, s);
            }
        }

        // Destello en el punto de impacto
        if (dryIdx > 0)
        {
            g.setGradientFill (juce::ColourGradient (t.flare.withAlpha (0.5f), markX, midY,
                                                     t.flare.withAlpha (0.0f), markX + 52.0f, midY, true));
            g.fillEllipse (markX - 52.0f, midY - 52.0f, 104.0f, 104.0f);

            g.setGradientFill (juce::ColourGradient (t.flare.withAlpha (0.0f), markX, area.getY() - 8.0f,
                                                     t.flare.withAlpha (0.8f), markX, midY, false));
            g.fillRect (markX - 0.75f, area.getY() - 8.0f, 1.5f, halfH + 8.0f);
            g.setGradientFill (juce::ColourGradient (t.flare.withAlpha (0.8f), markX, midY,
                                                     t.flare.withAlpha (0.0f), markX, area.getBottom() + 8.0f, false));
            g.fillRect (markX - 0.75f, midY, 1.5f, halfH + 8.0f);

            g.setGradientFill (juce::ColourGradient (t.flare.withAlpha (0.0f), markX - 70.0f, midY,
                                                     t.flare.withAlpha (0.7f), markX, midY, false));
            g.fillRect (markX - 70.0f, midY - 0.6f, 70.0f, 1.2f);
        }

        }   // fin de la zona con recorte de aparicion

        if (rv < 1.0f)
        {
            g.setGradientFill (juce::ColourGradient (t.flare.withAlpha (0.0f), revealX - 46.0f, 0.0f,
                                                     t.flare.withAlpha (0.55f * (1.0f - rv * 0.4f)), revealX, 0.0f, false));
            g.fillRect (revealX - 46.0f, area.getY() - 6.0f, 46.0f, area.getHeight() + 12.0f);
            g.setColour (juce::Colours::white.withAlpha (0.9f * (1.0f - rv * 0.5f)));
            g.fillRect (revealX - 1.0f, area.getY() - 10.0f, 2.0f, area.getHeight() + 20.0f);
        }

        // Posicion de reproduccion
        if (playhead >= 0.0f)
        {
            const float px = area.getX() + playhead * area.getWidth();
            g.setColour (t.text.withAlpha (0.2f));
            g.fillRect (px - 3.0f, area.getY() - 8.0f, 6.0f, area.getHeight() + 16.0f);
            g.setColour (t.text);
            g.fillRect (px - 1.0f, area.getY() - 8.0f, 2.0f, area.getHeight() + 16.0f);
        }

        // Leyenda
        g.setFont (rvfont::make (10.5f, true).withExtraKerningFactor (0.1f));
        float lx = b.getX() + 22.0f;
        const float ly = b.getBottom() - 24.0f;
        g.setColour (t.waveA2);
        g.fillEllipse (lx, ly + 4.0f, 7.0f, 7.0f);
        g.setColour (t.textDim);
        g.drawText (tr (mode == 0 ? "REVERSED BUILD-UP" : "FX RESULT"), (int) lx + 12, (int) ly, 130, 15, juce::Justification::centredLeft);
        lx += 150.0f;

        if (mode == 0 && dryIdx < n - 2)
        {
            g.setColour (t.waveB1);
            g.fillEllipse (lx, ly + 4.0f, 7.0f, 7.0f);
            g.setColour (t.textDim);
            g.drawText (exportsOriginal ? tr ("ORIGINAL") : tr ("ORIGINAL (preview only)"), (int) lx + 12, (int) ly, 220, 15, juce::Justification::centredLeft);
        }

        // Lo que la IA escucho (arriba) y lo que ajusto (abajo), para que se vea que trabajo
        if (aiHeard.isNotEmpty() || aiText.isNotEmpty())
        {
            const auto f = rvfont::make (10.0f, true).withExtraKerningFactor (0.05f);
            g.setFont (f);
            // fondo oscuro suave detras del texto: se lee aunque pase sobre la onda
            auto pill = [&] (int x, int y, int w, int h, const juce::String& txt, bool right)
            {
                const int tw = juce::jmin (w, f.getStringWidth (txt) + 14);
                const int px = right ? x + w - tw + 7 : x - 7;
                g.setColour (t.bgBottom.withAlpha (0.72f));
                g.fillRoundedRectangle ((float) px, (float) y - 1.0f, (float) tw, (float) h + 2.0f, 7.0f);
            };
            if (aiHeard.isNotEmpty())
            {
                pill (22, 27, (int) b.getWidth() - 44, 14, aiHeard, false);
                g.setColour (t.accent3.withAlpha (0.95f));
                g.drawText (aiHeard, 22, 27, (int) b.getWidth() - 44, 14, juce::Justification::centredLeft, true);
            }
            if (aiText.isNotEmpty())
            {
                const int x = (int) b.getX() + 360, y = (int) b.getBottom() - 25, w = (int) b.getWidth() - 380;
                pill (x, y, w, 15, aiText, true);
                g.setColour (t.accent3.withAlpha (0.95f));
                g.drawText (aiText, x, y, w, 15, juce::Justification::centredRight, true);
            }
        }
    }

    g.setGradientFill (juce::ColourGradient (t.edgeA.withAlpha (0.6f), b.getX(), 0.0f, t.edgeB.withAlpha (0.6f), b.getRight(), 0.0f, false));
    g.strokePath (panel, juce::PathStrokeType (1.2f));
}

// ==================================================================
// Vista de captura con seleccion
// ==================================================================
float CaptureView::toFraction (float x) const
{
    return juce::jlimit (0.0f, 1.0f, (x - 14.0f) / juce::jmax (1.0f, (float) getWidth() - 28.0f));
}

CaptureView::Drag CaptureView::hitTest (float x) const
{
    const float w = (float) getWidth() - 28.0f;
    const float xs = 14.0f + selStart * w, xe = 14.0f + selEnd * w;

    if (std::abs (x - xs) < 8.0f) return Drag::left;
    if (std::abs (x - xe) < 8.0f) return Drag::right;
    if (x > xs && x < xe)         return Drag::move;
    return Drag::create;
}

void CaptureView::mouseMove (const juce::MouseEvent& e)
{
    if (peaks.empty() || recording)
    {
        setMouseCursor (juce::MouseCursor::NormalCursor);
        return;
    }

    switch (hitTest (e.position.x))
    {
        case Drag::left:
        case Drag::right:  setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); break;
        case Drag::move:   setMouseCursor (juce::MouseCursor::DraggingHandCursor); break;
        default:           setMouseCursor (juce::MouseCursor::CrosshairCursor); break;
    }
}

void CaptureView::mouseDown (const juce::MouseEvent& e)
{
    if (peaks.empty() || recording)
        return;

    drag = hitTest (e.position.x);
    anchor = toFraction (e.position.x);
    moveOffset = anchor - selStart;
}

void CaptureView::mouseDrag (const juce::MouseEvent& e)
{
    if (peaks.empty() || recording || drag == Drag::none)
        return;

    const float f = toFraction (e.position.x);
    const float minW = 0.01f;

    switch (drag)
    {
        case Drag::create:
            selStart = juce::jmin (anchor, f);
            selEnd   = juce::jmax (anchor, f);
            if (selEnd - selStart < minW) selEnd = juce::jmin (1.0f, selStart + minW);
            break;
        case Drag::left:  selStart = juce::jmin (f, selEnd - minW); break;
        case Drag::right: selEnd   = juce::jmax (f, selStart + minW); break;
        case Drag::move:
        {
            const float len = selEnd - selStart;
            selStart = juce::jlimit (0.0f, 1.0f - len, f - moveOffset);
            selEnd = selStart + len;
            break;
        }
        default: break;
    }

    repaint();
    changed();
}

void CaptureView::mouseDoubleClick (const juce::MouseEvent&)
{
    if (peaks.empty() || recording)
        return;

    selStart = 0.0f;
    selEnd = 1.0f;
    repaint();
    changed();
}

void CaptureView::paint (juce::Graphics& g)
{
    if (theme == nullptr)
        return;

    const auto& t = *theme;
    auto b = getLocalBounds().toFloat();
    auto panel = makePanelPath (b.reduced (0.5f), t.cut * 0.6f, t.radius * 0.8f);

    g.setGradientFill (juce::ColourGradient (t.wfTop.withAlpha (0.92f), 0.0f, b.getY(),
                                             t.wfBottom.withAlpha (0.92f), 0.0f, b.getBottom(), false));
    g.fillPath (panel);

    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (panel, {});

    auto area = juce::Rectangle<float> (14.0f, 10.0f, b.getWidth() - 28.0f, b.getHeight() - 20.0f);
    const float midY = area.getCentreY();
    const float halfH = area.getHeight() * 0.5f;

    g.setColour (t.grid.withMultipliedAlpha (2.0f));
    g.drawHorizontalLine ((int) midY, b.getX(), b.getRight());

    if (peaks.empty())
    {
        g.setColour (t.textDim);
        g.setFont (rvfont::make (12.5f, false).withExtraKerningFactor (0.04f));
        g.drawText (tr ("YOUR CAPTURE APPEARS HERE  -  drag to choose the part to use"),
                    getLocalBounds(), juce::Justification::centred);
    }
    else
    {
        const int n = (int) peaks.size();
        const float step = area.getWidth() / (float) n;
        const float xs = area.getX() + selStart * area.getWidth();
        const float xe = area.getX() + selEnd * area.getWidth();

        for (int i = 0; i < n; ++i)
        {
            const float x = area.getX() + (float) i * step;
            const float h = juce::jmax (1.0f, peaks[(size_t) i] * halfH);
            const bool inside = (x + step * 0.5f) >= xs && (x + step * 0.5f) <= xe;
            g.setColour (inside ? t.waveA2 : t.textDim.withAlpha (0.55f));
            g.fillRect (x, midY - h, juce::jmax (1.0f, step - 0.5f), h * 2.0f);
        }

        if (! recording)
        {
            auto sel = juce::Rectangle<float> (xs, area.getY() - 4.0f, juce::jmax (2.0f, xe - xs), area.getHeight() + 8.0f);
            g.setColour (t.accent.withAlpha (0.16f));
            g.fillRoundedRectangle (sel, 5.0f);
            g.setColour (t.accent.withAlpha (0.95f));
            g.drawRoundedRectangle (sel, 5.0f, 1.5f);

            g.setColour (t.light ? t.accent : juce::Colours::white);
            for (float hx : { xs, xe })
                g.fillRoundedRectangle (hx - 2.0f, midY - 11.0f, 4.0f, 22.0f, 2.0f);

            g.setColour (t.text.withAlpha (0.85f));
            g.setFont (rvfont::make (10.0f, true).withExtraKerningFactor (0.12f));
            g.drawText (tr ("SELECTED"), (int) xs + 6, (int) sel.getY() + 1, 80, 12, juce::Justification::centredLeft);
        }

        if (playhead >= 0.0f)
        {
            g.setColour (t.text);
            g.fillRect (area.getX() + playhead * area.getWidth() - 1.0f, area.getY() - 4.0f, 2.0f, area.getHeight() + 8.0f);
        }
    }

    if (recording)
    {
        g.setColour (t.rec);
        g.fillEllipse (b.getRight() - 78.0f, 12.0f, 8.0f, 8.0f);
        g.setColour (t.text);
        g.setFont (rvfont::make (10.5f, true).withExtraKerningFactor (0.12f));
        g.drawText (tr ("REC"), (int) b.getRight() - 64, 9, 40, 14, juce::Justification::centredLeft);
    }

    g.setGradientFill (juce::ColourGradient (t.edgeA.withAlpha (0.5f), b.getX(), 0.0f, t.edgeB.withAlpha (0.5f), b.getRight(), 0.0f, false));
    g.strokePath (panel, juce::PathStrokeType (1.1f));
}

// ==================================================================
// Medidor
// ==================================================================
void LevelMeter::paint (juce::Graphics& g)
{
    if (theme == nullptr)
        return;

    const auto& t = *theme;
    auto b = getLocalBounds().toFloat();
    auto bar = b.withTrimmedBottom (18.0f).reduced (5.0f, 0.0f);

    const int segs = 20;
    const float segH = bar.getHeight() / (float) segs;
    const float db = juce::Decibels::gainToDecibels (display, -60.0f);
    const float norm = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    const int lit = (int) std::round (norm * (float) segs);

    for (int s = 0; s < segs; ++s)
    {
        const float y = bar.getBottom() - (float) (s + 1) * segH;
        auto r = juce::Rectangle<float> (bar.getX(), y + 1.0f, bar.getWidth(), segH - 2.0f);
        const float frac = ((float) s + 0.5f) / (float) segs;
        const auto col = frac > 0.9f ? t.accent2 : (frac > 0.7f ? t.accent : t.accent3);

        if (s < lit)
        {
            if (! t.light)
            {
                g.setColour (col.withAlpha (0.25f));
                g.fillRoundedRectangle (r.expanded (1.5f), 2.5f);
            }
            g.setColour (col);
        }
        else
        {
            g.setColour (t.text.withAlpha (0.08f));
        }

        g.fillRoundedRectangle (r, 1.5f);
    }

    {
        const float pdb = juce::Decibels::gainToDecibels (peakHold, -60.0f);
        const float pn = juce::jlimit (0.0f, 1.0f, (pdb + 60.0f) / 60.0f);
        if (pn > 0.02f)
        {
            const float py = bar.getBottom() - pn * bar.getHeight();
            g.setColour (t.text.withAlpha (0.9f));
            g.fillRect (bar.getX(), py - 1.0f, bar.getWidth(), 2.0f);
        }
    }

    g.setColour (t.textDim);
    g.setFont (rvfont::make (10.5f, true).withExtraKerningFactor (0.1f));
    g.drawText (tr (label), getLocalBounds().removeFromBottom (16), juce::Justification::centred);
}

// ==================================================================
ReverseVerbAudioProcessorEditor::ReverseVerbAudioProcessorEditor (ReverseVerbAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    i18n::setLang (readSetting ("language", "en") == "es" ? 1 : 0);

    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (canvas);
    canvas.onPaint = [this] (juce::Graphics& g) { paintCanvas (g); };

    if (! proc.hasSavedUiTheme())                                   // plugin nuevo: usa el theme favorito del usuario
        proc.setUiTheme (juce::jlimit (0, getNumThemes() - 1, readSetting ("defaultTheme", "0").getIntValue()));
    themeIndex = juce::jlimit (0, getNumThemes() - 1, proc.getUiTheme());
    lookAndFeel.setTheme (getTheme (themeIndex));

    waveform.theme = &lookAndFeel.theme;
    captureView.theme = &lookAndFeel.theme;
    dragZone.theme = &lookAndFeel.theme;
    dropOverlay.theme = &lookAndFeel.theme;
    inMeter.theme = &lookAndFeel.theme;
    outMeter.theme = &lookAndFeel.theme;

    // Botones principales
    captureButton.setComponentID ("capture");
    playButton.setComponentID ("play");
    previewButton.setComponentID ("preview");
    exportButton.setComponentID ("export");

    canvas.addAndMakeVisible (captureButton);
    canvas.addAndMakeVisible (clearButton);
    canvas.addAndMakeVisible (playButton);
    canvas.addAndMakeVisible (previewButton);
    canvas.addAndMakeVisible (exportButton);
    canvas.addAndMakeVisible (dragZone);
    canvas.addAndMakeVisible (waveform);
    canvas.addAndMakeVisible (waveFx);
    waveFx.wf = &waveform;
    canvas.addAndMakeVisible (captureView);
    captureView.onSelectionChanged = [this] (float s, float e)
    {
        proc.setSelection (s, e);
    };
    canvas.addAndMakeVisible (inMeter);
    canvas.addAndMakeVisible (outMeter);

    captureButton.onClick = [this]
    {
        statusMessage.clear();
        if (proc.isCapturing() || proc.isArmed()) proc.stopCapture();
        else                    proc.startCapture();
    };

    clearButton.onClick = [this]
    {
        proc.clearCapture();
        statusMessage = tr ("Capture cleared.");
        lastCapturedPeaksLen = -1;
        refreshWaveform();
    };

    playButton.onClick = [this]
    {
        statusMessage.clear();
        if (proc.isPlayingSource())
            proc.stopPlaySource();
        else if (proc.hasCapture())
            proc.startPlaySource();
        else
            statusMessage = tr ("Nothing to play. Capture some audio first.");
    };

    previewButton.onClick = [this]
    {
        statusMessage.clear();
        if (proc.isPreviewing())
            proc.stopPreview();
        else
        {
            proc.startPreview();
            if (proc.isPreviewing())
                refreshWaveform();
            else
                statusMessage = tr ("Nothing to preview. Capture some audio first.");
        }
    };

    exportButton.onClick = [this]
    {
        auto file = proc.exportWav (false);
        statusMessage = file.existsAsFile() ? tr ("Saved:") + " " + file.getFullPathName()
                                            : tr ("Nothing to export. Capture some audio first.");
        refreshWaveform();
    };

    dragZone.getFile = [this] { return proc.exportWav (true); };

    // Estado
    canvas.addAndMakeVisible (statusLabel);
    statusLabel.setJustificationType (juce::Justification::centredLeft);
    statusLabel.setFont (rvfont::make (12.5f, false));

    // Presets
    canvas.addAndMakeVisible (presetBox);
    fillPresetBox();
    presetBox.setTextWhenNothingSelected (tr ("Choose preset..."));
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0)
            proc.applyFactoryPreset (idx);
    };

    canvas.addAndMakeVisible (prevPreset);
    canvas.addAndMakeVisible (nextPreset);

    auto stepPreset = [this] (int delta)
    {
        const int count = presetBox.getNumItems();
        if (count <= 0)
            return;

        int idx = presetBox.getSelectedItemIndex();
        idx = idx < 0 ? (delta > 0 ? 0 : count - 1) : (idx + delta + count) % count;
        presetBox.setSelectedItemIndex (idx, juce::sendNotificationSync);
    };

    prevPreset.onClick = [stepPreset] { stepPreset (-1); };
    nextPreset.onClick = [stepPreset] { stepPreset (1); };

    // Selector de tema visual
    canvas.addAndMakeVisible (themeBox);
    for (int i = 0; i < getNumThemes(); ++i)
        themeBox.addItem (getTheme (i).name, i + 1);

    themeBox.setSelectedItemIndex (themeIndex, juce::dontSendNotification);
    themeBox.onChange = [this]
    {
        const int idx = themeBox.getSelectedItemIndex();
        if (idx >= 0)
            applyTheme (idx);
    };

    canvas.addAndMakeVisible (themeStar);
    themeStar.onClick = [this]
    {
        const bool isDef = readSetting ("defaultTheme", "0").getIntValue() == themeIndex;
        writeSetting ("defaultTheme", juce::String (isDef ? 0 : themeIndex));    // clic otra vez = volver al theme original
        updateThemeStar();
    };
    updateThemeStar();

    canvas.addAndMakeVisible (saveButton);
    canvas.addAndMakeVisible (loadButton);
    saveButton.setTooltip ("Save your current sound as a preset. You can put it in a folder.");
    loadButton.setTooltip ("Open your saved presets (organized in folders), delete them, or open the folder.");

    // Mis presets: carpeta Documentos\RIFT\Presets (con subcarpetas para organizarlos)
    auto presetsDir = [] ()
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                       .getChildFile ("RIFT").getChildFile ("Presets");
        dir.createDirectory();
        return dir;
    };

    saveButton.onClick = [this, presetsDir]
    {
        auto root = presetsDir();

        juce::StringArray folders;
        folders.add (tr ("(no folder)"));
        for (auto& d : root.findChildFiles (juce::File::findDirectories, false))
            folders.add (d.getFileName());
        folders.sortNatural();

        auto* aw = new juce::AlertWindow (tr ("Save preset"), tr ("Name your preset and choose where to keep it."),
                                          juce::MessageBoxIconType::NoIcon, this);
        aw->addTextEditor ("name", "", tr ("Name:"));
        aw->addComboBox ("folder", folders, tr ("Folder:"));
        aw->addTextEditor ("newfolder", "", tr ("...or new folder:"));
        aw->addButton (tr ("Save"), 1, juce::KeyPress (juce::KeyPress::returnKey));
        aw->addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

        juce::Component::SafePointer<ReverseVerbAudioProcessorEditor> safe (this);

        aw->enterModalState (true, juce::ModalCallbackFunction::create ([safe, aw, root] (int result)
        {
            if (result != 1 || safe.getComponent() == nullptr)
                return;

            auto name = juce::File::createLegalFileName (aw->getTextEditorContents ("name").trim());
            if (name.isEmpty())
            {
                safe->statusMessage = tr ("Preset not saved: it needs a name.");
                return;
            }

            auto newFolder = juce::File::createLegalFileName (aw->getTextEditorContents ("newfolder").trim());
            auto* combo = aw->getComboBoxComponent ("folder");
            const juce::String chosen = (combo != nullptr && combo->getSelectedItemIndex() > 0) ? combo->getText() : juce::String();

            auto dir = root;
            if (newFolder.isNotEmpty())  dir = root.getChildFile (newFolder);
            else if (chosen.isNotEmpty()) dir = root.getChildFile (chosen);
            dir.createDirectory();

            auto f = dir.getChildFile (name + ".rvpreset");
            const bool existed = f.existsAsFile();

            if (safe->proc.savePreset (f))
                safe->statusMessage = tr (existed ? "Preset replaced:" : "Preset saved:") + " "
                                      + (dir == root ? juce::String() : dir.getFileName() + " / ") + name;
            else
                safe->statusMessage = tr ("Could not save the preset.");
        }), true);
    };

    loadButton.onClick = [this, presetsDir]
    {
        auto root = presetsDir();

        auto files = std::make_shared<std::vector<juce::File>>();
        juce::PopupMenu menu;

        // Presets sueltos
        auto rootPresets = root.findChildFiles (juce::File::findFiles, false, "*.rvpreset");
        rootPresets.sort();

        // Carpetas
        auto dirs = root.findChildFiles (juce::File::findDirectories, false);
        dirs.sort();

        for (auto& d : dirs)
        {
            juce::PopupMenu sub;
            auto list = d.findChildFiles (juce::File::findFiles, false, "*.rvpreset");
            list.sort();

            for (auto& f : list)
            {
                files->push_back (f);
                sub.addItem (1000 + (int) files->size() - 1, f.getFileNameWithoutExtension());
            }

            if (list.isEmpty())
                sub.addItem (-1, tr ("(empty)"), false, false);

            menu.addSubMenu (d.getFileName(), sub);
        }

        if (! dirs.isEmpty() && ! rootPresets.isEmpty())
            menu.addSeparator();

        for (auto& f : rootPresets)
        {
            files->push_back (f);
            menu.addItem (1000 + (int) files->size() - 1, f.getFileNameWithoutExtension());
        }

        if (dirs.isEmpty() && rootPresets.isEmpty())
            menu.addItem (-1, tr ("No saved presets yet - use SAVE"), false, false);

        // Borrar
        juce::PopupMenu del;
        const int baseDel = 5000;
        for (int i = 0; i < (int) files->size(); ++i)
        {
            auto f = (*files)[(size_t) i];
            auto label = (f.getParentDirectory() == root ? juce::String() : f.getParentDirectory().getFileName() + " / ")
                         + f.getFileNameWithoutExtension();
            del.addItem (baseDel + i, label);
        }

        menu.addSeparator();
        if (! files->empty())
            menu.addSubMenu (tr ("Delete a preset..."), del);
        menu.addItem (2, tr ("Open presets folder"));

        juce::Component::SafePointer<ReverseVerbAudioProcessorEditor> safe (this);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&loadButton),
                            [safe, files, root] (int id)
        {
            if (id == 0 || safe.getComponent() == nullptr)
                return;

            if (id == 2)
            {
                root.startAsProcess();
                return;
            }

            if (id >= 5000)
            {
                const int idx = id - 5000;
                if (idx >= 0 && idx < (int) files->size())
                {
                    auto f = (*files)[(size_t) idx];
                    juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, tr ("Delete preset"),
                                                        tr ("Delete") + " \"" + f.getFileNameWithoutExtension() + "\"?", tr ("Delete"), tr ("Cancel"), safe.getComponent(),
                                                        juce::ModalCallbackFunction::create ([safe, f] (int r)
                    {
                        if (r == 1 && safe.getComponent() != nullptr)
                            safe->statusMessage = f.deleteFile() ? tr ("Preset deleted.") : tr ("Could not delete the preset.");
                    }));
                }
                return;
            }

            const int idx = id - 1000;
            if (idx >= 0 && idx < (int) files->size())
            {
                auto f = (*files)[(size_t) idx];
                safe->statusMessage = safe->proc.loadPreset (f) ? tr ("Preset loaded:") + " " + f.getFileNameWithoutExtension()
                                                                : tr ("Could not load that preset.");
            }
        });
    };

    canvas.addAndMakeVisible (autoToggle);
    autoAtt = std::make_unique<ButtonAtt> (proc.apvts, "auto", autoToggle);

    // Perillas
    setupKnob (sizeSlider,   sizeLabel,   "SIZE",    0);
    setupKnob (toneSlider,   toneLabel,   "TONE",    1);
    setupKnob (widthSlider,  widthLabel,  "WIDTH",   2);
    setupKnob (curveSlider,  curveLabel,  "CURVE",   3);
    setupKnob (fadeSlider,   fadeLabel,   "FADE IN", 4);
    setupKnob (gapSlider,    gapLabel,    "GAP",     5);
    setupKnob (lowcutSlider, lowcutLabel, "LOW CUT", 6);
    setupKnob (depthSlider,  depthLabel,  "DEPTH",   7);
    setupKnob (outputSlider, outputLabel, "OUTPUT",  8);

    sizeAtt   = std::make_unique<SliderAtt> (proc.apvts, "size",   sizeSlider);
    toneAtt   = std::make_unique<SliderAtt> (proc.apvts, "tone",   toneSlider);
    widthAtt  = std::make_unique<SliderAtt> (proc.apvts, "width",  widthSlider);
    curveAtt  = std::make_unique<SliderAtt> (proc.apvts, "curve",  curveSlider);
    fadeAtt   = std::make_unique<SliderAtt> (proc.apvts, "fadein", fadeSlider);
    gapAtt    = std::make_unique<SliderAtt> (proc.apvts, "gap",    gapSlider);
    lowcutAtt = std::make_unique<SliderAtt> (proc.apvts, "lowcut", lowcutSlider);
    depthAtt  = std::make_unique<SliderAtt> (proc.apvts, "depth",  depthSlider);
    outputAtt = std::make_unique<SliderAtt> (proc.apvts, "output", outputSlider);

    auto percent = [] (double v) { return juce::String ((int) std::round (v * 100.0)) + "%"; };
    auto parse   = [] (const juce::String& t) { return (double) t.getDoubleValue() / 100.0; };

    for (auto* s : { &sizeSlider, &toneSlider, &widthSlider, &curveSlider, &depthSlider, &fadeSlider })
    {
        s->textFromValueFunction = percent;
        s->valueFromTextFunction = parse;
        s->updateText();
    }

    gapSlider.textFromValueFunction = [] (double v) { return juce::String ((int) std::round (v)) + " ms"; };
    gapSlider.valueFromTextFunction = [] (const juce::String& t) { return (double) t.getDoubleValue(); };
    gapSlider.updateText();

    lowcutSlider.textFromValueFunction = [] (double v) { return juce::String ((int) std::round (v)) + " Hz"; };
    lowcutSlider.valueFromTextFunction = [] (const juce::String& t) { return (double) t.getDoubleValue(); };
    lowcutSlider.updateText();

    outputSlider.textFromValueFunction = [] (double v) { return juce::String (v, 1) + " dB"; };
    outputSlider.valueFromTextFunction = [] (const juce::String& t) { return (double) t.getDoubleValue(); };
    outputSlider.updateText();

    // ---------------- Laboratorio de efectos ----------------
    {
        auto addKnob = [this] (const char* id, const char* text, int page, int fmt, const char* tip)
        {
            auto k = std::make_unique<FxKnob>();
            k->page = page;
            k->id = id;
            k->en = text;
            setupKnob (k->s, k->l, text, 0);
            k->att = std::make_unique<SliderAtt> (proc.apvts, id, k->s);

            if (auto* prm = proc.apvts.getParameter (id))
                k->s.setDoubleClickReturnValue (true, (double) prm->convertFrom0to1 (prm->getDefaultValue()));

            if (fmt == 0)
            {
                k->s.textFromValueFunction = [] (double v) { return juce::String ((int) std::round (v * 100.0)) + "%"; };
                k->s.valueFromTextFunction = [] (const juce::String& t) { return (double) t.getDoubleValue() / 100.0; };
            }
            else if (fmt == 1)
            {
                k->s.textFromValueFunction = [] (double v) { return juce::String (v > 0.05 ? "+" : "") + juce::String (v, 1) + " st"; };
                k->s.valueFromTextFunction = [] (const juce::String& t) { return (double) t.getDoubleValue(); };
            }
            else if (fmt == 2)
            {
                k->s.textFromValueFunction = [] (double v)
                {
                    return v >= 1000.0 ? juce::String (v / 1000.0, 1) + " kHz" : juce::String ((int) std::round (v)) + " Hz";
                };
                k->s.valueFromTextFunction = [] (const juce::String& t)
                {
                    return t.containsIgnoreCase ("k") ? (double) t.getDoubleValue() * 1000.0 : (double) t.getDoubleValue();
                };
            }
            else
            {
                k->s.textFromValueFunction = [] (double v) { return juce::String (v, 2) + " Hz"; };
                k->s.valueFromTextFunction = [] (const juce::String& t) { return (double) t.getDoubleValue(); };
            }

            k->s.updateText();
            k->s.setTooltip (tip);
            fxKnobs.push_back (std::move (k));
        };

        auto addCombo = [this] (const char* id, const char* caption, int page, const char* tip)
        {
            auto c = std::make_unique<FxCombo>();
            c->page = page;
            c->caption = caption;

            if (auto* prm = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
            {
                c->c.addItemList (prm->choices, 1);
                choiceBoxes.push_back ({ &c->c, prm->choices });
            }

            c->att = std::make_unique<ComboAtt> (proc.apvts, id, c->c);
            c->c.setTooltip (tip);
            canvas.addChildComponent (c->c);
            fxCombos.push_back (std::move (c));
        };

        // Pestañas: 0 SPACE, 1 RISER, 2 PITCH, 3 DIST, 4 MOD, 5 FILTER, 6 TIME, 7 DELAY
        addKnob ("rvbmix",   "REVERB MIX", 0, 0, "Amount of reverb: the build-up in RISER mode, the tail in THROW mode.");

        addKnob ("pitch",    "PITCH",      2, 1, "Shift the pitch in semitones. Double click to reset.");
        addKnob ("formant",  "FORMANT",    2, 1, "Change the voice character without changing the pitch (deeper / smaller).");
        addKnob ("harmmix",  "HARM MIX",   2, 0, "Volume of the harmony voices.");
        addCombo ("harm",    "HARMONY",    2, "Add extra voices on top: octaves, fifths, thirds or a full stack.");

        addKnob ("drive",    "DRIVE",      3, 0, "How hard the sound is pushed.");
        addKnob ("disttone", "TONE",       3, 0, "Dark to bright after the distortion.");
        addKnob ("distmix",  "MIX",        3, 0, "Blend between clean and distorted.");
        addCombo ("disttype","DISTORTION", 3, "Soft = warm, Trap = hard and gritty, Fold = metallic, Crush = digital lo-fi.");

        addKnob ("modamt",   "AMOUNT",     4, 0, "How strong the modulation is.");
        addKnob ("modrate",  "RATE",       4, 3, "Speed of the modulation (pitch of the voice for ROBOT).");
        addCombo ("modtype", "MODULATION", 4, "Flanger, Chorus, Robot voice or Auto-Pan.");

        addKnob ("cutoff",   "CUTOFF",     5, 2, "Filter frequency (center in Telephone, closed point in Sweeps).");
        addKnob ("reso",     "RESONANCE",  5, 0, "Emphasis around the cutoff.");
        addCombo ("ftype",   "FILTER",     5, "Low pass, High pass, Telephone, or a Sweep that opens / closes over the clip.");

        addKnob ("timeamt",  "AMOUNT",     6, 0, "How much of the clip is affected.");
        addCombo ("timefx",  "TIME FX",    6, "Reverse, Tape Stop, Tape Start, Stutter or a Stutter that speeds up.");

        addKnob ("delfb",    "FEEDBACK",   7, 0, "How many echoes you hear.");
        addKnob ("delmix",   "MIX",        7, 0, "Volume of the echoes.");
        addKnob ("deltone",  "TONE",       7, 0, "Dark to bright echoes.");
        addCombo ("deltype", "DELAY",      7, "Throw = echoes of the end of the sound, Ping-Pong = bouncing left and right.");

        // Modo
        if (auto* prm = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("mode")))
            modeBox.addItemList (prm->choices, 1);
        modeAtt = std::make_unique<ComboAtt> (proc.apvts, "mode", modeBox);

        const char* modeTips[3] = { "Reverse-reverb build-up that ends where your sound starts.",
                                    "Your sound with the effects, followed by a reverb tail and echoes.",
                                    "Your sound with the effects only (no reverb tail)." };
        for (int i = 0; i < 3; ++i)
        {
            canvas.addAndMakeVisible (modePills[i]);
            modePills[i].setTooltip (modeTips[i]);
            modePills[i].onClick = [this, i] { modeBox.setSelectedItemIndex (i, juce::sendNotificationSync); };
        }

        const char* tabNames[8] = { "SPACE", "RISER", "PITCH", "DIST", "MOD", "FILTER", "TIME", "DELAY" };
        for (int i = 0; i < 8; ++i)
        {
            canvas.addAndMakeVisible (tabButtons[i]);
            tabButtons[i].setButtonText (tabNames[i]);
            tabButtons[i].onClick = [this, i] { setPage (i); };
        }
    }

    // Selectores
    canvas.addAndMakeVisible (lengthBox);
    canvas.addAndMakeVisible (tremBox);

    if (auto* lengthParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("length")))
        { lengthBox.addItemList (lengthParam->choices, 1); choiceBoxes.push_back ({ &lengthBox, lengthParam->choices }); }
    if (auto* tremParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("tremolo")))
        { tremBox.addItemList (tremParam->choices, 1); choiceBoxes.push_back ({ &tremBox, tremParam->choices }); }

    lengthAtt = std::make_unique<ComboAtt> (proc.apvts, "length",  lengthBox);
    tremAtt   = std::make_unique<ComboAtt> (proc.apvts, "tremolo", tremBox);

    {
        static const char* fxOnIds[7] = { "spaceon", "harmon", "distn", "modn", "filtn", "timen", "deln" };
        for (int i = 0; i < 7; ++i)
        {
            canvas.addAndMakeVisible (fxOn[i]);
            fxOnAtt[i] = std::make_unique<ButtonAtt> (proc.apvts, fxOnIds[i], fxOn[i]);
            fxOn[i].onStateChange = [this] { layoutPage(); updateModeDimming(); canvas.repaint(); };
        }
    }

    canvas.addAndMakeVisible (aiToggle);
    aiAtt = std::make_unique<ButtonAtt> (proc.apvts, "ai", aiToggle);

    canvas.addAndMakeVisible (dryToggle);
    dryAtt = std::make_unique<ButtonAtt> (proc.apvts, "dry", dryToggle);

    // Tempo y compas
    canvas.addAndMakeVisible (sigBox);
    canvas.addAndMakeVisible (bpmSlider);
    canvas.addAndMakeVisible (bpmAutoToggle);
    canvas.addAndMakeVisible (timeLabel);

    bpmSlider.setSliderStyle (juce::Slider::LinearBar);
    bpmSlider.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 60, 24);
    bpmSlider.setNumDecimalPlacesToDisplay (0);

    if (auto* sigParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("timesig")))
        sigBox.addItemList (sigParam->choices, 1);

    // Fuente: dos botones que controlan el parametro "source"
    if (auto* srcParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("source")))
        sourceBox.addItemList (srcParam->choices, 1);

    sourceAtt  = std::make_unique<ComboAtt>  (proc.apvts, "source",  sourceBox);
    bpmAtt     = std::make_unique<SliderAtt> (proc.apvts, "bpm",     bpmSlider);
    sigAtt     = std::make_unique<ComboAtt>  (proc.apvts, "timesig", sigBox);
    bpmAutoAtt = std::make_unique<ButtonAtt> (proc.apvts, "bpmauto", bpmAutoToggle);

    bpmSlider.textFromValueFunction = [] (double v) { return juce::String ((int) std::round (v)) + " BPM"; };
    bpmSlider.valueFromTextFunction = [] (const juce::String& t) { return (double) t.getDoubleValue(); };
    bpmSlider.updateText();

    canvas.addAndMakeVisible (vocalPill);
    canvas.addAndMakeVisible (instrPill);
    vocalPill.onClick = [this] { sourceBox.setSelectedItemIndex (0, juce::sendNotificationSync); };
    instrPill.onClick = [this] { sourceBox.setSelectedItemIndex (1, juce::sendNotificationSync); };

    timeLabel.setJustificationType (juce::Justification::centredRight);
    timeLabel.setFont (rvfont::make (11.5f, true).withExtraKerningFactor (0.08f));

    canvas.addChildComponent (dropOverlay);

    // Comparar A / B (guarda y recupera todos los ajustes)
    canvas.addAndMakeVisible (abA);
    canvas.addAndMakeVisible (abB);

    auto snapshotParams = [this] (std::vector<float>& v)
    {
        v.clear();
        for (auto* prm : proc.getParameters())
            v.push_back (prm->getValue());
    };

    auto restoreParams = [this] (const std::vector<float>& v)
    {
        auto& params = proc.getParameters();
        for (int i = 0; i < params.size() && i < (int) v.size(); ++i)
            params[i]->setValueNotifyingHost (v[(size_t) i]);
    };

    auto switchAB = [this, snapshotParams, restoreParams] (int target)
    {
        if (target == abCurrent)
            return;

        snapshotParams (abValues[abCurrent]);
        abCurrent = target;

        if (abStored[target])
            restoreParams (abValues[target]);
        else
            abStored[target] = true;   // B empieza como copia de A

        abA.setToggleState (abCurrent == 0, juce::dontSendNotification);
        abB.setToggleState (abCurrent == 1, juce::dontSendNotification);
    };

    abA.setToggleState (true, juce::dontSendNotification);
    abA.onClick = [switchAB] { switchAB (0); };
    abB.onClick = [switchAB] { switchAB (1); };

    // Repetir la vista previa
    canvas.addAndMakeVisible (loopButton);
    loopButton.setClickingTogglesState (true);
    loopButton.onClick = [this] { proc.setLoopPreview (loopButton.getToggleState()); };

    // Restablecer perillas con doble clic
    {
        const char* ids[9] = { "size", "tone", "width", "curve", "fadein", "gap", "lowcut", "depth", "output" };
        for (int i = 0; i < 9; ++i)
            if (auto* prm = proc.apvts.getParameter (ids[i]))
                knobs[i]->setDoubleClickReturnValue (true, (double) prm->convertFrom0to1 (prm->getDefaultValue()));
    }

    // Selector de idioma y boton de tutorial
    canvas.addAndMakeVisible (languageBox);
    languageBox.addItem ("English", 1);
    languageBox.addItem (juce::String::fromUTF8 ("Espa\303\261ol"), 2);
    languageBox.setSelectedId (i18n::getLang() + 1, juce::dontSendNotification);
    languageBox.onChange = [this]
    {
        const int l = juce::jlimit (0, 1, languageBox.getSelectedId() - 1);
        i18n::setLang (l);
        writeSetting ("language", l == 1 ? "es" : "en");
        applyLanguage();
    };

    canvas.addAndMakeVisible (aboutButton);
    aboutButton.onClick = [this] { showAbout(); };
    canvas.addAndMakeVisible (tutorialButton);
    tutorialButton.onClick = [this] { startTutorial(); };

    canvas.addAndMakeVisible (sizeButton);
    sizeButton.onClick = [this]
    {
        if (juce::ModifierKeys::currentModifiers.isShiftDown()) { showFps = ! showFps; fpsT0 = 0.0; fpsCount = 0; return; }   // diagnostico oculto
        showSizeMenu();
    };

    canvas.addAndMakeVisible (fpsButton);
    fpsButton.setClickingTogglesState (true);
    fpsButton.setButtonText ("FPS");
    fpsButton.onClick = [this]
    {
        showFps = fpsButton.getToggleState();
        fpsT0 = 0.0; fpsCount = 0; fpsValue = 0.0f;
        if (! showFps) fpsButton.setButtonText ("FPS");
    };

    canvas.addAndMakeVisible (animBox);
    animBox.addItem (juce::String (juce::CharPointer_UTF8 ("Anim: \xe2\x88\x9e FPS")), 1);
    animBox.addItem ("Anim: 60 FPS", 2);
    animBox.addItem ("Anim: 30 FPS", 3);
    animBox.addItem ("Anim: Off", 4);
    animBox.onChange = [this]
    {
        const int id = animBox.getSelectedId();
        if (id <= 3) { animFps = id == 1 ? 0 : (id == 2 ? 60 : 30); writeSetting ("animFps", juce::String (animFps)); }
        setAnimLevel (id <= 3 ? 2 : 0, true);
    };
    {
        const int f = readSetting ("animFps", "60").getIntValue();
        animFps = f <= 0 ? 0 : (f >= 50 ? 60 : 30);                 // 0 = infinito (sigue al monitor)
        const int saved = readSetting ("animLevel", "2").getIntValue();
        setAnimLevel (saved <= 0 ? 0 : 2, false);                   // la opcion Ligera ya no existe: pasa a Total
    }

    // Intro + mini tutorial
    tutorial.theme = &lookAndFeel.theme;
    tutorial.drawLogo = [this] (juce::Graphics& g, float x, float y, float s) { drawLogo (g, x, y, s); };
    tutorial.onLanguage = [this] (int l) { languageBox.setSelectedId (l + 1, juce::sendNotificationSync); };
    tutorial.onClose = [] { writeSetting ("tutorialSeen", "1"); };
    mainSteps =
    {
        { "Welcome to RIFT",
          "Create risers, vocal throws, transitions and creative FX with a single plugin. Take a 30 second tour?",
          {} },
        { "1. Bring your sound",
          "Drop any audio file here, or press CAPTURE and play your audio in your DAW. Then drag over it to choose the part you want.",
          [this] { return captureView.getBounds(); } },
        { "2. Choose a mode",
          "RISER builds up into your sound. THROW adds echoes and a reverb tail after it. PROCESSED only changes the sound.",
          [this] { return modePills[0].getBounds().getUnion (modePills[2].getBounds()); } },
        { "AI ENHANCE",
          "Optional. ON = the AI listens to your sound and to what you want to do, and adjusts every effect so it blends in smoothly and naturally. OFF = no AI is used.",
          [this] { return aiToggle.getBounds().expanded (4); } },
        { "3. Shape the sound",
          "Move the knobs and the result updates by itself. Want more? ADVANCED unlocks pitch, distortion, filter, delay and more.",
          [this] { return simpleMode ? contentArea : tabButtons[0].getBounds().getUnion (tabButtons[7].getBounds()).getUnion (contentArea); } },
        { "Presets",
          "Start from a ready-made preset. In ADVANCED you can also keep your own sounds with SAVE and LOAD.",
          [this] { return simpleMode ? prevPreset.getBounds().getUnion (nextPreset.getBounds())
                                     : prevPreset.getBounds().getUnion (nextPreset.getBounds()).getUnion (saveButton.getBounds()).getUnion (loadButton.getBounds()); } },
        { "4. Your result",
          "This is the finished effect. Press PREVIEW to listen to it.",
          [this] { return waveform.getBounds(); } },
        { "5. Use it",
          "Drag the result into your DAW playlist, or save it with EXPORT WAV.",
          [this] { return captureButton.getBounds().getUnion (dragZone.getBounds()); } },
        { "Simple or Advanced",
          "SIMPLE shows only the essentials. Switch to ADVANCED any time for every control.",
          [this] { return simpleBtn.getBounds().getUnion (advancedBtn.getBounds()); } },
        { "Window size",
          "Pick the plugin size here, from 80% to 150%. You can also set your favorite size as the default for new plugins, or drag the bottom-right corner.",
          [this] { return sizeButton.getBounds(); } },
        { "Animations",
          "Choose how smooth the visuals are: the infinity symbol (unlimited FPS, follows your monitor), 60 or 30 FPS. Pick Off if your computer needs a break. Each theme has its own effects.",
          [this] { return animBox.getBounds(); } },
        { "You're ready!",
          "Hover over any control to see what it does. Press the ? button to see this tour again, and change the language next to it.",
          {} }
    };
    tutorial.steps = mainSteps;
    tutorial.onClose = [] { writeSetting ("tutorialSeen", "1"); };

    // Mini tutorial que se muestra la primera vez que se pasa a AVANZADO: solo lo que es nuevo
    advSteps =
    {
        { "Welcome to ADVANCED",
          "Here is what is new in this view. A quick tour of only the extra controls.",
          {} },
        { "Effect tabs",
          "Each tab is a different effect: SPACE, RISER, PITCH, DIST, MOD, FILTER, TIME and DELAY. A dot next to a name means that effect is active.",
          [this] { return tabButtons[0].getBounds().getUnion (tabButtons[7].getBounds()); } },
        { "Effect ON / OFF",
          "Every effect has its own ON / OFF switch, so you can use only the reverb, or only the effects you want.",
          [this] { for (auto& t : fxOn) if (t.isVisible()) return t.getBounds().expanded (4); return contentArea; } },
        { "A / B and your presets",
          "A / B lets you compare two versions of your sound. SAVE keeps your sound as your own preset, and LOAD opens your saved presets, folders included.",
          [this] { return abA.getBounds().getUnion (abB.getBounds()).getUnion (saveButton.getBounds()).getUnion (loadButton.getBounds()); } },
        { "Timing, source and options",
          "TEMPO SYNC follows your DAW's tempo. SOURCE tunes the effects for VOCAL or INSTRUMENT. MOTION makes the riser pulse, INCLUDE ORIGINAL adds your sound after it, and AUTO CAPTURE records when you press play in your DAW.",
          [this] { return stripPanel; } },
        { "PLAY and LOOP",
          "PLAY lets you listen to your captured sound. LOOP repeats the preview while you tweak the knobs.",
          [this] { return playButton.getBounds().getUnion (loopButton.getBounds()); } },
        { "That is everything new!",
          "Hover over any control to see what it does. The ? button replays the full tour.",
          {} }
    };
    canvas.addChildComponent (tutorial);

    canvas.addAndMakeVisible (simpleBtn);
    canvas.addAndMakeVisible (advancedBtn);
    simpleBtn.setClickingTogglesState (false);
    advancedBtn.setClickingTogglesState (false);
    simpleBtn.onClick   = [this] { setSimpleMode (true,  true); };
    advancedBtn.onClick = [this]
    {
        setSimpleMode (false, true);

        if (readSetting ("advTutorialSeen", "0") != "1" && ! tutorial.isVisible())
        {
            ReverseVerbAudioProcessorEditor* const self = this;
            juce::Component::SafePointer<ReverseVerbAudioProcessorEditor> safe (self);
            juce::MessageManager::callAsync ([safe]
                                             { if (safe != nullptr && ! safe->tutorial.isVisible()) safe->startAdvancedTutorial(); });
        }
    };
    simpleMode = readSetting ("uiMode", "simple") != "advanced";
    kH = simpleMode ? kHSimple : kHAdvanced;

    applyLanguage();

    setPage (0);
    applyTheme (themeIndex);
    refreshWaveform();
    layoutContent();
    applyModeVisibility();

    if (readSetting ("tutorialSeen", "0") != "1")
        startTutorial();

    // Ventana con tamaño ajustable (mantiene la proporcion)
    const int startW = proc.hasSavedUiWidth() ? juce::jlimit (560, 1350, proc.getUiWidth())
                                              : juce::jlimit (560, 1350, (int) std::round (900.0 * juce::jlimit (62, 150, readSetting ("defaultScale", "100").getIntValue()) / 100.0));   // leer antes de que los limites lo cambien
    setResizable (true, true);
    setResizeLimits (560, (int) std::round (560.0 * kH / kW), 1350, (int) std::round (1350.0 * kH / kW));
    getConstrainer()->setFixedAspectRatio ((double) kW / (double) kH);

    setSize (startW, (int) std::round ((double) startW * (double) kH / (double) kW));

    {
        juce::Random r (2024);
        for (auto& m : motes)
        {
            m.x = r.nextFloat() * (float) kW;
            m.y = r.nextFloat() * (float) kH;
            m.vx = (r.nextFloat() - 0.5f) * 0.25f;
            m.vy = 0.12f + r.nextFloat() * 0.35f;
            m.size = 1.2f + r.nextFloat() * 2.4f;
            m.phase = r.nextFloat() * 6.28f;
            m.alpha = 0.25f + r.nextFloat() * 0.45f;
        }
    }
    collectAnimTargets();

    applyTiming();
}

ReverseVerbAudioProcessorEditor::~ReverseVerbAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

juce::Rectangle<int> ReverseVerbAudioProcessorEditor::logoRect() const
{
    return juce::Rectangle<int> (headerPanel.getX() + 18, headerPanel.getY() + 11, 34, 34).expanded (30);
}

void ReverseVerbAudioProcessorEditor::applyScalePercent (int pct)
{
    const int w = juce::jlimit (560, 1350, (int) std::round (900.0 * (double) pct / 100.0));
    setSize (w, (int) std::round ((double) w * (double) kH / (double) kW));
}

void ReverseVerbAudioProcessorEditor::showSizeMenu()
{
    const int cur = (int) std::round ((double) getWidth() * 100.0 / (double) kW);
    const int defPct = readSetting ("defaultScale", "100").getIntValue();
    static const int sizes[] = { 80, 90, 100, 110, 125, 150 };

    juce::PopupMenu m;
    for (int i = 0; i < 6; ++i)
    {
        auto label = juce::String (sizes[i]) + "%";
        if (sizes[i] == (defPct > 0 ? defPct : 100)) label << " / " << tr ("Default");
        m.addItem (i + 1, label, true, std::abs (cur - sizes[i]) <= 1);
    }
    m.addSeparator();
    m.addItem (100, tr ("Set current size as default"));
    m.addItem (101, tr ("Reset default size to 100%"));

    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&sizeButton).withMinimumWidth (240),
                     [this, safe = juce::Component::SafePointer<ReverseVerbAudioProcessorEditor> (this)] (int r)
    {
        if (safe == nullptr || r == 0) return;
        if (r >= 1 && r <= 6) applyScalePercent (sizes[r - 1]);
        else if (r == 100) writeSetting ("defaultScale", juce::String (juce::jlimit (62, 150, (int) std::round ((double) getWidth() * 100.0 / (double) kW))));
        else if (r == 101) writeSetting ("defaultScale", "100");
    });
}

int ReverseVerbAudioProcessorEditor::animBoxId() const
{
    if (animLevel == 0) return 4;
    return animFps == 0 ? 1 : (animFps >= 60 ? 2 : 3);
}

void ReverseVerbAudioProcessorEditor::applyTiming()
{
    const bool infinite = animLevel >= 2 && animFps == 0;

    if (infinite)
    {
        if (vblank == nullptr)
            vblank = std::make_unique<juce::VBlankAttachment> (this, [this] { runAnimations(); });
        startTimerHz (30);                                          // la logica del plugin sigue a 30 Hz
    }
    else
    {
        vblank.reset();
        startTimerHz (animLevel == 0 ? 20 : (animLevel >= 2 ? animFps : 30));
    }
}

void ReverseVerbAudioProcessorEditor::setAnimLevel (int level, bool save)
{
    animLevel = juce::jlimit (0, 2, level);
    lookAndFeel.animLevel = animLevel;
    animBox.setSelectedId (animBoxId(), juce::dontSendNotification);
    if (save) writeSetting ("animLevel", juce::String (animLevel));

    activeMotes = animLevel >= 2 ? 32 : 7;
    waveform.setAnimated (animLevel > 0);
    waveform.animLevel = animLevel;
    waveFx.setVisible (animLevel >= 2);
    lastAmbientRect = {};

    if (animLevel == 0)
    {
        logoGlow = 0.0f;
        for (auto* b : animButtons) { b->getProperties().remove ("a"); b->getProperties().remove ("h"); }
        for (auto* sl : animKnobs)  { sl->getProperties().remove ("h"); sl->getProperties().remove ("r"); sl->getProperties().remove ("pv"); }
    }

    applyTiming();
    pendingMoteReseed = true;
    canvas.repaint();
}

void ReverseVerbAudioProcessorEditor::collectAnimTargets()
{
    animButtons.clear();
    animKnobs.clear();

    std::function<void (juce::Component&)> walk = [&] (juce::Component& c)
    {
        for (auto* child : c.getChildren())
        {
            if (child == &tutorial || child == &dropOverlay)
                continue;

            if (auto* b = dynamic_cast<juce::Button*> (child))
            {
                animButtons.push_back (b);
                if (b->getComponentID() != "capture")
                    b->setBufferedToImage (true);      // se guarda como imagen: redibujar la zona no la recalcula
            }
            else if (dynamic_cast<juce::ComboBox*> (child) != nullptr || dynamic_cast<WaveformView*> (child) != nullptr)
                child->setBufferedToImage (true);
            else if (auto* sl = dynamic_cast<juce::Slider*> (child))
            {
                sl->setBufferedToImage (true);
                if (sl->getSliderStyle() == juce::Slider::RotaryHorizontalVerticalDrag
                    || sl->getSliderStyle() == juce::Slider::Rotary
                    || sl->getSliderStyle() == juce::Slider::RotaryHorizontalDrag
                    || sl->getSliderStyle() == juce::Slider::RotaryVerticalDrag)
                    animKnobs.push_back (sl);
            }
            else
                walk (*child);
        }
    };
    walk (canvas);
}

// Transiciones suaves: botones, interruptores y perillas
void ReverseVerbAudioProcessorEditor::tickAnimations (float dt, bool lightsDue, bool travelDue)
{
    const float f30 = juce::jlimit (0.2f, 6.0f, dt * 30.0f);          // cuantos "pasos de 30 Hz" han pasado de verdad
    auto approach = [f30] (float cur, float target, float k)
    {
        const float d = target - cur;
        const float kk = 1.0f - std::pow (1.0f - k, f30);
        return std::abs (d) < 0.015f ? target : cur + d * kk;
    };

    for (auto* b : animButtons)
    {
        auto& props = b->getProperties();
        const float ta = b->getToggleState() ? 1.0f : 0.0f;
        const float th = (b->isShowing() && b->isEnabled() && b->isMouseOver (true)) ? 1.0f : 0.0f;

        if (! props.contains ("a"))
        {
            props.set ("a", ta);
            props.set ("h", th);
            continue;
        }

        const float a0 = (float) props["a"], h0 = (float) props["h"];
        const float a1 = approach (a0, ta, 0.34f), h1 = approach (h0, th, 0.38f);

        const bool travelling = animLevel >= 2 && (a1 > 0.5f || h1 > 0.05f) && travelDue;

        if (a1 != a0 || h1 != h0 || travelling)
        {
            props.set ("a", a1);
            props.set ("h", h1);
            if (b->isShowing()) b->repaint();
        }
    }

    lookAndFeel.animTime += dt;
    const bool knobLights = (animLevel >= 2) && lightsDue;

    for (auto* sl : animKnobs)
    {
        if (knobLights && sl->isShowing() && sl->isEnabled())
            sl->repaint();

        auto& props = sl->getProperties();
        const float th = (sl->isMouseOverOrDragging() && sl->isShowing()) ? 1.0f : 0.0f;
        const float v = (float) sl->getValue();

        if (! props.contains ("pv"))
        {
            props.set ("pv", v); props.set ("h", 0.0f); props.set ("r", 0.0f);
            continue;
        }

        float r = (float) props["r"];
        const float h0 = (float) props["h"];
        const float h1 = approach (h0, th, 0.36f);

        if (std::abs (v - (float) props["pv"]) > 1.0e-5f)
        {
            if (! juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown() && sl->isShowing())
                r = 1.0f;                       // cambio sin tocar la perilla (preset, automatizacion)
            props.set ("pv", v);
        }

        const float r1 = r > 0.02f ? r * std::pow (0.87f, f30) : 0.0f;

        if (h1 != h0 || r1 != (float) props["r"] || r != (float) props["r"])
        {
            props.set ("h", h1);
            props.set ("r", r1);
            if (sl->isShowing()) sl->repaint();
        }
    }
}

// Particulas de fondo: cada theme tiene las suyas (solo visuales)
void ReverseVerbAudioProcessorEditor::respawnMote (Mote& m, bool anywhere)
{
    auto& r = juce::Random::getSystemRandom();
    const float W = (float) kW, H = (float) kH;
    const int st = lookAndFeel.theme.style;

    m.phase = r.nextFloat() * 6.28f;
    m.alpha = 0.25f + r.nextFloat() * 0.45f;
    m.size = 1.2f + r.nextFloat() * 2.4f;
    m.x = r.nextFloat() * W;
    m.vx = (r.nextFloat() - 0.5f) * 0.25f;
    m.vy = 0.12f + r.nextFloat() * 0.35f;
    m.y = anywhere ? r.nextFloat() * H : H + 10.0f;

    switch (st)
    {
        case 1:   // Orbit: polvo lunar en orbitas elipticas alrededor del centro
            m.a = r.nextFloat() * 6.28f; m.rad = 120.0f + r.nextFloat() * 380.0f;
            m.ecc = 0.28f + r.nextFloat() * 0.3f; m.spd = (0.002f + r.nextFloat() * 0.004f) * (r.nextBool() ? 1.0f : -1.0f);
            m.size = 1.0f + r.nextFloat() * 2.0f;
            break;
        case 2:   // Carbon: destellos que aparecen y se apagan
            m.y = r.nextFloat() * H; m.size = 1.0f + r.nextFloat() * 1.6f; m.spd = 0.05f + r.nextFloat() * 0.07f;
            m.phase = anywhere ? r.nextFloat() * 6.28f : 0.0f;
            break;
        case 3:   // Toxic: burbujas que suben
            m.size = 2.5f + r.nextFloat() * 6.5f; m.vy = 0.35f + r.nextFloat() * 0.6f; m.vx = 0.0f;
            break;
        case 4:   // Crystal: esquirlas girando lentamente
            m.size = 2.5f + r.nextFloat() * 4.5f; m.vy = (r.nextFloat() - 0.5f) * 0.25f; m.vx = 0.05f + r.nextFloat() * 0.18f;
            m.y = r.nextFloat() * H; m.x = anywhere ? m.x : -10.0f; m.a = r.nextFloat() * 6.28f; m.spd = (r.nextFloat() - 0.5f) * 0.05f;
            break;
        case 5:   // Frost: nieve que cae
            m.size = 1.5f + r.nextFloat() * 3.2f; m.vy = -(0.25f + m.size * 0.12f); m.y = anywhere ? m.y : -10.0f; m.a = r.nextFloat() * 6.28f;
            break;
        case 6:   // Crimson: brasas que suben rapido y se enfrian
            m.size = 1.4f + r.nextFloat() * 2.6f; m.vy = 0.5f + r.nextFloat() * 0.9f; m.vx = (r.nextFloat() - 0.5f) * 0.4f;
            m.spd = 0.0035f + r.nextFloat() * 0.004f; m.a = anywhere ? r.nextFloat() : 1.0f;   // a = vida restante
            break;
        default: break;
    }
}

void ReverseVerbAudioProcessorEditor::tickMotes (float level, float dt)
{
    const float kt = juce::jlimit (0.2f, 6.0f, dt * 15.0f);     // el movimiento original estaba pensado a 15 pasos por segundo
    if (pendingMoteReseed)
    {
        pendingMoteReseed = false;
        for (auto& m : motes) respawnMote (m, true);
        canvas.repaint();
    }

    const float boost = 1.0f + 5.0f * juce::jlimit (0.0f, 1.0f, level);
    const int st = lookAndFeel.theme.style;
    const float W = (float) kW, H = (float) kH;

    for (int mi = 0; mi < activeMotes; ++mi)
    {
        auto& m = motes[(size_t) mi];
        const auto oldR = juce::Rectangle<int> ((int) m.x - 14, (int) m.y - 14, 29, 29);
        m.phase += 0.045f * kt;

        switch (st)
        {
            case 1:
                m.a += m.spd * (1.0f + 2.0f * level) * kt;
                m.x = W * 0.5f + std::cos (m.a) * m.rad;
                m.y = H * 0.42f + std::sin (m.a) * m.rad * m.ecc;
                break;
            case 2:
                m.phase += m.spd * 2.0f * kt;
                if (m.phase > 12.57f) { respawnMote (m, true); m.phase = 0.0f; }
                break;
            case 3:
                m.y -= m.vy * boost * kt;
                m.x += std::sin (m.phase * 1.3f) * 0.45f * kt;
                if (m.y < -12.0f) respawnMote (m, false);
                break;
            case 4:
                m.x += m.vx * (1.0f + level * 3.0f) * kt; m.y += (m.vy + std::sin (m.phase * 0.5f) * 0.12f) * kt; m.a += m.spd * kt;
                if (m.x > W + 12.0f) respawnMote (m, false);
                break;
            case 5:
                m.y -= m.vy * (1.0f + level) * kt;   // vy negativo: cae
                m.x += (std::sin (m.phase * 0.6f) * 0.35f + m.vx * 0.3f) * kt; m.a += 0.01f * kt;
                if (m.y > H + 12.0f) respawnMote (m, false);
                break;
            case 6:
                m.y -= m.vy * boost * kt; m.x += (m.vx + std::sin (m.phase * 2.2f) * 0.3f) * kt; m.a -= m.spd * (1.0f + level) * kt;
                if (m.a <= 0.0f || m.y < -10.0f) { respawnMote (m, false); m.a = 1.0f; m.y = H * (0.55f + 0.45f * juce::Random::getSystemRandom().nextFloat()); }
                break;
            default:
                m.y -= m.vy * boost * kt;
                m.x += (m.vx + std::sin (m.phase * 0.7f) * 0.18f) * kt;
                if (m.y < -10.0f) { m.y = H + 10.0f; m.x = juce::Random::getSystemRandom().nextFloat() * W; }
                if (m.x < -10.0f) m.x = W + 10.0f;
                if (m.x > W + 10.0f) m.x = -10.0f;
                break;
        }

        canvas.repaint (oldR.getUnion (juce::Rectangle<int> ((int) m.x - 14, (int) m.y - 14, 29, 29)));
    }
}

void ReverseVerbAudioProcessorEditor::drawMotes (juce::Graphics& g)
{
    const auto& t = lookAndFeel.theme;
    const float lv = juce::jlimit (0.0f, 1.0f, logoGlow);
    const float PI = juce::MathConstants<float>::pi;

    auto star4 = [&] (float x, float y, float r, juce::Colour c, float al)
    {
        g.setColour (c.withAlpha (juce::jlimit (0.0f, 1.0f, al)));
        g.drawLine (x - r, y, x + r, y, 1.0f);
        g.drawLine (x, y - r, x, y + r, 1.0f);
        g.fillEllipse (x - 1.1f, y - 1.1f, 2.2f, 2.2f);
    };

    for (int mi = 0; mi < activeMotes; ++mi)
    {
        const auto& m = motes[(size_t) mi];
        if (! g.getClipBounds().intersects (juce::Rectangle<int> ((int) m.x - 16, (int) m.y - 16, 32, 32))) continue;
        const float tw = 0.5f + 0.5f * std::sin (m.phase * 1.7f);
        const float base = m.alpha * (1.0f + 0.8f * lv);

        switch (t.style)
        {
            case 1:   // Orbit: motas lunares
            {
                g.setColour (t.accent2.withAlpha (0.10f * base));
                g.fillEllipse (m.x - m.size * 2.5f, m.y - m.size * 2.5f, m.size * 5.0f, m.size * 5.0f);
                g.setColour (juce::Colour (0xffe9defa).withAlpha (juce::jmin (0.9f, base * (0.5f + 0.5f * tw))));
                g.fillEllipse (m.x - m.size * 0.5f, m.y - m.size * 0.5f, m.size, m.size);
                break;
            }
            case 2:   // Carbon: destellos metalicos
            {
                const float k = std::pow (juce::jmax (0.0f, std::sin (m.phase * 0.5f)), 6.0f);
                if (k > 0.03f)
                    star4 (m.x, m.y, 2.0f + 5.0f * k * m.size, juce::Colours::white, 0.9f * k);
                break;
            }
            case 3:   // Toxic: burbujas verdes huecas con brillo
            {
                g.setColour (t.accent.withAlpha (juce::jmin (0.7f, base * 0.9f)));
                g.drawEllipse (m.x - m.size, m.y - m.size, m.size * 2.0f, m.size * 2.0f, 1.2f);
                g.setColour (t.accent.withAlpha (0.07f + 0.05f * tw));
                g.fillEllipse (m.x - m.size, m.y - m.size, m.size * 2.0f, m.size * 2.0f);
                g.setColour (juce::Colours::white.withAlpha (0.55f * base));
                g.fillEllipse (m.x - m.size * 0.45f, m.y - m.size * 0.6f, m.size * 0.45f, m.size * 0.45f);
                break;
            }
            case 4:   // Crystal: esquirlas romboidales que centellean
            {
                juce::Path d;
                const float s = m.size;
                d.startNewSubPath (0.0f, -s * 1.5f); d.lineTo (s, 0.0f); d.lineTo (0.0f, s * 1.5f); d.lineTo (-s, 0.0f); d.closeSubPath();
                d.applyTransform (juce::AffineTransform::rotation (m.a).translated (m.x, m.y));
                const float gl = std::pow (juce::jmax (0.0f, std::sin (m.phase * 1.2f + m.a)), 8.0f);
                g.setColour (t.accent3.withAlpha (juce::jmin (0.6f, base * 0.55f + 0.25f * gl)));
                g.fillPath (d);
                g.setColour (juce::Colours::white.withAlpha (0.25f + 0.65f * gl));
                g.strokePath (d, juce::PathStrokeType (0.8f));
                if (gl > 0.4f) star4 (m.x, m.y, 5.0f * gl, juce::Colours::white, gl);
                break;
            }
            case 5:   // Frost: copos de nieve
            {
                const auto c = t.accent2;
                if (m.size > 2.6f)
                {
                    g.setColour (c.withAlpha (juce::jmin (0.85f, base + 0.2f)));
                    for (int k = 0; k < 3; ++k)
                    {
                        const float a = m.a + (float) k * PI / 3.0f;
                        g.drawLine (m.x - std::cos (a) * m.size, m.y - std::sin (a) * m.size,
                                    m.x + std::cos (a) * m.size, m.y + std::sin (a) * m.size, 1.0f);
                    }
                }
                else
                {
                    g.setColour (c.withAlpha (juce::jmin (0.9f, base + 0.25f)));
                    g.fillEllipse (m.x - m.size * 0.6f, m.y - m.size * 0.6f, m.size * 1.2f, m.size * 1.2f);
                }
                break;
            }
            case 6:   // Crimson: brasas
            {
                const float life = juce::jlimit (0.0f, 1.0f, m.a);
                const float fl = 0.65f + 0.35f * std::sin (m.phase * 6.0f);
                const auto hot = juce::Colour (0xffffc04a).interpolatedWith (t.accent, 1.0f - life);
                const float s = m.size * (0.4f + 0.6f * life);
                g.setColour (hot.withAlpha (0.16f * life * fl));
                g.fillEllipse (m.x - s * 3.0f, m.y - s * 3.0f, s * 6.0f, s * 6.0f);
                g.setColour (hot.withAlpha (juce::jmin (0.95f, life * fl * 1.1f)));
                g.fillEllipse (m.x - s * 0.5f, m.y - s * 0.5f, s, s);
                break;
            }
            default:  // RIFT: estrellas titilantes
            {
                const float al = m.alpha * (0.35f + 0.65f * tw) * (1.0f + 0.8f * lv);
                const auto col = (m.size > 2.2f ? t.accent3 : t.accent2);
                g.setColour (col.withAlpha (juce::jmin (0.9f, al * 0.22f)));
                g.fillEllipse (m.x - m.size * 2.2f, m.y - m.size * 2.2f, m.size * 4.4f, m.size * 4.4f);
                g.setColour (juce::Colours::white.withAlpha (juce::jmin (0.95f, al)));
                g.fillEllipse (m.x - m.size * 0.5f, m.y - m.size * 0.5f, m.size, m.size);
                if (m.size > 2.9f && tw > 0.8f) star4 (m.x, m.y, 4.0f, juce::Colours::white, (tw - 0.8f) * 4.0f);
                break;
            }
        }
    }
}

void ReverseVerbAudioProcessorEditor::applyTheme (int index)
{
    themeIndex = juce::jlimit (0, getNumThemes() - 1, index);
    proc.setUiTheme (themeIndex);
    updateThemeStar();
    pendingMoteReseed = true;

    const auto& t = getTheme (themeIndex);
    lookAndFeel.setTheme (t);

    for (int i = 0; i < 9; ++i)
    {
        knobs[i]->setColour (juce::Slider::rotarySliderFillColourId, t.knob[i]);
        knobLabels[i]->setColour (juce::Label::textColourId, t.light ? t.knob[i].darker (0.2f) : t.knob[i].brighter (0.2f));
    }

    for (auto& k : fxKnobs)
    {
        const auto col = t.knob[k->page % 9];
        k->s.setColour (juce::Slider::rotarySliderFillColourId, col);
        k->l.setColour (juce::Label::textColourId, t.light ? col.darker (0.2f) : col.brighter (0.2f));
    }

    captureButton.setColour (juce::TextButton::buttonOnColourId, t.rec);
    playButton.setColour    (juce::TextButton::buttonOnColourId, t.accent3.interpolatedWith (t.accent, 0.3f));
    previewButton.setColour (juce::TextButton::buttonOnColourId, t.good.darker (0.15f));

    statusLabel.setColour (juce::Label::textColourId, t.textDim);
    timeLabel.setColour   (juce::Label::textColourId, t.text.withAlpha (0.85f));

    sendLookAndFeelChange();
    repaint();
}

void ReverseVerbAudioProcessorEditor::setupKnob (juce::Slider& s, juce::Label& l,
                                                 const juce::String& text, int)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                           juce::MathConstants<float>::pi * 2.8f, true);
    canvas.addAndMakeVisible (s);

    l.setText (text, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setFont (rvfont::make (11.5f, true).withExtraKerningFactor (0.14f));
    l.attachToComponent (&s, false);
    canvas.addAndMakeVisible (l);
}

void ReverseVerbAudioProcessorEditor::refreshWaveform()
{
    // Lo que la IA escucho y lo que ajusto (solo si esta activa)
    {
        const auto r = proc.getAiReport();
        juce::StringArray heard, did;
        juce::String goal;
        if (r.used)
        {
            for (int k = 0; k < r.detectKeys.size(); ++k)
            {
                const auto key = r.detectKeys[k];
                if (key.startsWith ("goal: "))           // lo que quieres hacer (leido de tus ajustes)
                    goal = tr (key.fromFirstOccurrenceOf ("goal: ", false, false).toRawUTF8());
                else
                    heard.add (tr (key.toRawUTF8()).replace ("%1", r.detectVals[k]));
            }
            auto db = [] (float v) { return juce::String ((int) std::round (v)); };
            if (r.noiseDb >= 1.0f) did.add (tr ("noise -%1 dB").replace ("%1", db (r.noiseDb)));
            if (r.deEssDb >= 1.0f) did.add (tr ("de-ess -%1 dB").replace ("%1", db (r.deEssDb)));
            if (r.gateDb  >= 1.0f) did.add (tr ("breaths -%1 dB").replace ("%1", db (r.gateDb)));
            if (r.duckDb  >= 1.0f) did.add (tr ("tail ducked -%1 dB").replace ("%1", db (r.duckDb)));
            for (int k = 0; k < r.actionKeys.size(); ++k)
                did.add (tr (r.actionKeys[k].toRawUTF8()).replace ("%1", r.actionVals[k]));
        }
        const auto sep = juce::String::fromUTF8 ("  \xc2\xb7  ");
        juce::String heardLine = heard.isEmpty() ? juce::String() : tr ("AI heard:") + " " + heard.joinIntoString (sep);
        if (goal.isNotEmpty())
            heardLine = tr ("You want:") + " " + goal + (heardLine.isEmpty() ? juce::String() : sep + heardLine);
        // texto completo al pasar el mouse (la linea de la onda puede cortarse con "...")
        {
            juce::String tip = tr ("RESULT: What you hear in Preview and in the export.");
            if (heardLine.isNotEmpty()) tip << "\n\n" << heardLine;
            if (did.size() > 0)         tip << "\n" << tr ("AI adjusted:") << " " << did.joinIntoString (sep);
            waveform.setTooltip (tip);
        }
        waveform.setAiText (heardLine,
                            did.isEmpty()   ? juce::String() : tr ("AI adjusted:") + " " + did.joinIntoString (sep));
    }

    std::vector<float> peaks;
    float dryStart = 0.0f;
    proc.getResultPeaks (peaks, 260, dryStart);

    if (peaks.empty())
        waveform.clearData (proc.hasCapture() ? "Press Preview to render the result."
                                              : "Press CAPTURE and hit PLAY in your DAW, or drop an audio file here.");
    else
        waveform.setData (peaks, dryStart);
}

// ------------------------------------------------------------------
// Dibujo del conjunto
// ------------------------------------------------------------------
void ReverseVerbAudioProcessorEditor::drawPanel (juce::Graphics& g, juce::Rectangle<int> r)
{
    const auto& t = lookAndFeel.theme;
    auto b = r.toFloat();
    auto path = makePanelPath (b.reduced (0.5f), t.cut * 0.8f, t.radius);

    g.setGradientFill (juce::ColourGradient (t.panelTint.withAlpha (t.panelAlphaTop), 0.0f, b.getY(),
                                             t.panelTint.withAlpha (t.panelAlphaBot), 0.0f, b.getBottom(), false));
    g.fillPath (path);

    g.setGradientFill (juce::ColourGradient (t.edgeA.withAlpha (0.55f), b.getX(), 0.0f,
                                             t.edgeB.withAlpha (0.55f), b.getRight(), 0.0f, false));
    g.strokePath (path, juce::PathStrokeType (1.1f));

    // Destellos en las esquinas cortadas
    if (t.cut > 0.5f)
    {
        const float c = t.cut * 0.8f;
        g.setColour (t.edgeB.withAlpha (0.95f));
        g.drawLine (b.getX(), b.getY() + c, b.getX() + c, b.getY(), 1.8f);
        g.drawLine (b.getRight() - c, b.getBottom(), b.getRight(), b.getBottom() - c, 1.8f);
        g.setColour (t.edgeA.withAlpha (0.95f));
        g.drawLine (b.getRight() - c, b.getY(), b.getRight(), b.getY() + c, 1.8f);
        g.drawLine (b.getX(), b.getBottom() - c, b.getX() + c, b.getBottom(), 1.8f);
    }
}

void ReverseVerbAudioProcessorEditor::drawLogo (juce::Graphics& g, float x, float y, float s)
{
    const auto& t = lookAndFeel.theme;
    const float cx = x + s * 0.5f, cy = y + s * 0.5f;

    g.setGradientFill (juce::ColourGradient (t.accent.withAlpha (0.4f), cx, cy, t.accent.withAlpha (0.0f), cx + s, cy, true));
    g.fillEllipse (cx - s, cy - s, s * 2.0f, s * 2.0f);

    const bool live = animLevel >= 2;
    const float T = lookAndFeel.animTime;

    if (t.logoStyle == 0)
    {
        float rs = s * 0.5f;
        juce::Graphics::ScopedSaveState ls (g);
        if (live)
        {
            rs *= 1.0f + 0.14f * std::sin (T * (t.style == 4 ? 4.0f : 2.2f));
            g.addTransform (juce::AffineTransform::rotation (t.style == 4 ? T * 0.9f : std::sin (T * 0.8f) * 0.25f, cx, cy));
        }
        drawSparkle (g, cx, cy, rs, t.light ? t.accent : juce::Colours::white);

        if (live && t.style == 1)    // Orbit: una luna gira alrededor del logo
        {
            const float oa = T * 1.6f;
            g.setColour (t.accent2.withAlpha (0.9f));
            g.fillEllipse (cx + std::cos (oa) * s * 0.78f - 2.0f, cy + std::sin (oa) * s * 0.78f * 0.5f - 2.0f, 4.0f, 4.0f);
        }
    }
    else if (t.logoStyle == 1)
    {
        const float hs[5] = { 0.25f, 0.42f, 0.62f, 0.82f, 1.0f };
        for (int i = 0; i < 5; ++i)
        {
            const float mod = live ? (t.style == 2 ? 0.62f + 0.38f * std::sin (T * 4.2f + (float) i * 1.3f)
                                                   : 0.88f + 0.12f * std::sin (T * 1.4f + (float) i * 0.8f)) : 1.0f;
            const float bh = s * 0.9f * hs[i] * mod;
            g.setGradientFill (juce::ColourGradient (t.accent2, 0.0f, y + s, t.accent, 0.0f, y, false));
            g.fillRoundedRectangle (x + 2.0f + (float) i * s * 0.2f, y + s * 0.95f - bh, s * 0.13f, bh, 2.0f);
        }
    }
    else
    {
        juce::Path v;
        v.startNewSubPath (x + s * 0.08f, y + s * 0.15f);
        v.lineTo (cx, y + s * 0.92f);
        v.lineTo (x + s * 0.92f, y + s * 0.15f);
        float lg = 1.0f;
        if (live) lg = (t.style == 6) ? 0.55f + 0.25f * std::sin (T * 13.0f) + 0.2f * std::sin (T * 23.0f + 1.0f)
                                      : 0.6f + 0.4f * std::sin (T * 3.0f);
        g.setColour (t.accent.withAlpha (0.3f * lg * 1.4f));
        g.strokePath (v, juce::PathStrokeType (7.0f + (live ? 4.0f * lg : 0.0f), juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
        g.setColour (t.accent2.withAlpha (live ? 0.7f + 0.3f * lg : 1.0f));
        g.strokePath (v, juce::PathStrokeType (3.2f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
        g.fillEllipse (cx - 2.5f, y + s * 0.18f, 5.0f, 5.0f);
    }
}

void ReverseVerbAudioProcessorEditor::drawBackdrop (juce::Graphics& g)
{
    const auto& t = lookAndFeel.theme;
    const float w = (float) kW, h = (float) kH;

    switch (t.fx)
    {
        case 1: // estrellas / destellos
        {
            juce::Random r (7);
            for (int i = 0; i < 60; ++i)
            {
                const float x = r.nextFloat() * w, y = r.nextFloat() * h;
                const float s = 0.6f + r.nextFloat() * 1.4f;
                g.setColour (t.text.withAlpha (0.08f + r.nextFloat() * 0.25f));
                g.fillEllipse (x, y, s, s);
            }
            for (int i = 0; i < 5; ++i)
                drawSparkle (g, r.nextFloat() * w, r.nextFloat() * h, 4.0f + r.nextFloat() * 4.0f, t.accent3.withAlpha (0.45f));
            break;
        }

        case 2: // planeta con anillo
        {
            const float cx = w * 0.5f, cy = 250.0f, R = 150.0f;
            g.setGradientFill (juce::ColourGradient (t.accent2.withAlpha (0.30f), cx - 40.0f, cy - 60.0f,
                                                     t.accent.withAlpha (0.0f), cx + R, cy + R, true));
            g.fillEllipse (cx - R, cy - R, R * 2.0f, R * 2.0f);
            g.setColour (t.accent2.withAlpha (0.28f));
            g.drawEllipse (cx - R, cy - R, R * 2.0f, R * 2.0f, 1.2f);

            juce::Path ring;
            ring.addEllipse (cx - 380.0f, cy - 52.0f, 760.0f, 104.0f);
            ring.applyTransform (juce::AffineTransform::rotation (-0.14f, cx, cy));
            g.setColour (t.accent2.withAlpha (0.12f));
            g.strokePath (ring, juce::PathStrokeType (8.0f));
            g.setColour (t.accent2.withAlpha (0.55f));
            g.strokePath (ring, juce::PathStrokeType (1.4f));

            juce::Random r (5);
            for (int i = 0; i < 40; ++i)
            {
                g.setColour (t.text.withAlpha (0.1f + r.nextFloat() * 0.2f));
                g.fillEllipse (r.nextFloat() * w, r.nextFloat() * h, 1.4f, 1.4f);
            }
            break;
        }

        case 3: // rayas diagonales de acero
        {
            g.setColour (t.text.withAlpha (0.10f));
            for (auto strip : { juce::Rectangle<int> (10, 100, 26, kH - 200),
                                juce::Rectangle<int> (kW - 36, 100, 26, kH - 200) })
            {
                juce::Graphics::ScopedSaveState s (g);
                g.reduceClipRegion (strip);
                for (int y = strip.getY() - 40; y < strip.getBottom() + 40; y += 8)
                    g.drawLine ((float) strip.getX(), (float) y + 26.0f, (float) strip.getRight(), (float) y, 2.0f);
            }

            g.setColour (t.text.withAlpha (0.025f));
            for (int y = 0; y < kH; y += 4)
                g.drawHorizontalLine (y, 0.0f, w);
            break;
        }

        case 4: // rejilla toxica
        {
            g.setColour (t.accent.withAlpha (0.07f));
            for (int i = 0; i < 18; ++i)
            {
                const float y = h - 10.0f - std::pow ((float) i / 17.0f, 2.0f) * h * 0.55f;
                g.drawHorizontalLine ((int) y, 0.0f, w);
            }
            for (int i = -14; i <= 14; ++i)
                g.drawLine (w * 0.5f + (float) i * 18.0f, h * 0.45f, w * 0.5f + (float) i * 90.0f, h, 1.0f);

            g.setColour (t.accent.withAlpha (0.03f));
            for (int y = 0; y < kH; y += 3)
                g.drawHorizontalLine (y, 0.0f, w);
            break;
        }

        case 5: // cristales
        {
            juce::Random r (3);
            for (int i = 0; i < 16; ++i)
            {
                const float cx = (r.nextBool() ? r.nextFloat() * 0.25f : 0.75f + r.nextFloat() * 0.25f) * w;
                const float cy = h * (0.15f + r.nextFloat() * 0.85f);
                const float s = 30.0f + r.nextFloat() * 90.0f;
                juce::Path p;
                p.startNewSubPath (cx, cy - s);
                p.lineTo (cx + s * 0.5f, cy - s * 0.1f);
                p.lineTo (cx + s * 0.2f, cy + s * 0.8f);
                p.lineTo (cx - s * 0.4f, cy + s * 0.3f);
                p.closeSubPath();
                g.setColour (t.accent.withAlpha (0.04f + r.nextFloat() * 0.07f));
                g.fillPath (p);
                g.setColour (t.accent2.withAlpha (0.16f));
                g.strokePath (p, juce::PathStrokeType (0.9f));
            }
            break;
        }

        case 6: // grietas rojas
        {
            juce::Random r (9);
            for (int k = 0; k < 9; ++k)
            {
                juce::Path p;
                float x = r.nextBool() ? 0.0f : w, y = r.nextFloat() * h;
                p.startNewSubPath (x, y);
                const float dir = x < 1.0f ? 1.0f : -1.0f;
                for (int s = 0; s < 9; ++s)
                {
                    x += dir * (20.0f + r.nextFloat() * 40.0f);
                    y += (r.nextFloat() - 0.5f) * 80.0f;
                    p.lineTo (x, y);
                }
                g.setColour (t.accent.withAlpha (0.10f));
                g.strokePath (p, juce::PathStrokeType (5.0f));
                g.setColour (t.accent.withAlpha (0.45f));
                g.strokePath (p, juce::PathStrokeType (0.9f));
            }
            break;
        }

        case 7: // nubes y montañas suaves
        {
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.5f), w * 0.25f, 120.0f,
                                                     juce::Colours::white.withAlpha (0.0f), w * 0.25f + 420.0f, 120.0f, true));
            g.fillAll();

            juce::Path hills;
            hills.startNewSubPath (0.0f, h);
            juce::Random r (21);
            float y = h * 0.78f;
            for (float x = 0.0f; x <= w + 40.0f; x += 40.0f)
            {
                y = juce::jlimit (h * 0.62f, h * 0.9f, y + (r.nextFloat() - 0.5f) * 60.0f);
                hills.lineTo (x, y);
            }
            hills.lineTo (w, h);
            hills.closeSubPath();
            g.setColour (juce::Colour (0xff6b7bb8).withAlpha (0.14f));
            g.fillPath (hills);
            break;
        }

        default: break;
    }
}

// Efecto ambiente propio de cada theme (solo en Total). Se repinta solo la franja por donde pasa.
juce::Rectangle<int> ReverseVerbAudioProcessorEditor::ambientRect() const
{
    const float T = lookAndFeel.animTime, W = (float) kW, H = (float) kH;
    auto fr = [] (float v) { return v - std::floor (v); };

    switch (lookAndFeel.theme.style)
    {
        case 0: { const float r = fr (T * 0.2f) * 430.0f + 8.0f; const auto c = logoRect().getCentre(); return juce::Rectangle<int> (c.x - (int) r, c.y - (int) r, (int) r * 2, (int) r * 2); }
        case 1: { const float a = T * 0.35f; const float x = W * 0.5f + std::cos (a) * 380.0f, y = 250.0f + std::sin (a) * 52.0f;
                  return juce::Rectangle<int> ((int) x - 140, (int) y - 140, 280, 280); }
        case 2: { const float ph = fr (T * 0.12f) * 1.6f; const float x = -150.0f + ph * (W + 300.0f); return juce::Rectangle<int> ((int) x - 190, 0, 280, 340); }
        case 3: { const float y = fr (T * 0.2f) * H; return juce::Rectangle<int> (0, (int) y - 70, kW, 76); }
        case 4: { const float x = fr (T * 0.06f) * (W + 400.0f) - 200.0f; return juce::Rectangle<int> ((int) x - 130, 0, 330, 340); }
        case 5: return juce::Rectangle<int> (0, 0, kW, 80);
        case 6: return juce::Rectangle<int> (0, kH - 130, kW, 130);
        default: return {};
    }
}

void ReverseVerbAudioProcessorEditor::drawAmbient (juce::Graphics& g)
{
    const auto& t = lookAndFeel.theme;
    const float T = lookAndFeel.animTime, W = (float) kW, H = (float) kH;
    auto fr = [] (float v) { return v - std::floor (v); };
    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (ambientRect().expanded (2));

    switch (t.style)
    {
        case 0: // Default: onda de choque que sale del logo
        {
            const float ph = fr (T * 0.2f), r = ph * 430.0f + 8.0f;
            const auto c = logoRect().getCentre().toFloat();
            g.setColour (t.accent3.withAlpha (0.35f * (1.0f - ph) * (1.0f - ph)));
            g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.6f);
            g.setColour (t.accent2.withAlpha (0.12f * (1.0f - ph)));
            g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 6.0f);
            break;
        }
        case 1: // Orbit: un satelite recorre el anillo del planeta
        {
            const float a = T * 0.35f;
            juce::Point<float> p (std::cos (a) * 380.0f, std::sin (a) * 52.0f);
            p = p.transformedBy (juce::AffineTransform::rotation (-0.14f)) + juce::Point<float> (W * 0.5f, 250.0f);
            g.setGradientFill (juce::ColourGradient (t.accent2.withAlpha (0.7f), p.x, p.y, t.accent2.withAlpha (0.0f), p.x + 16.0f, p.y, true));
            g.fillEllipse (p.x - 16.0f, p.y - 16.0f, 32.0f, 32.0f);
            g.setColour (juce::Colour (0xfff1e8ff)); g.fillEllipse (p.x - 2.6f, p.y - 2.6f, 5.2f, 5.2f);
            break;
        }
        case 2: // Carbon: destello diagonal de metal pulido
        {
            const float ph = fr (T * 0.12f) * 1.6f;
            if (ph < 1.0f)
            {
                const float x = -150.0f + ph * (W + 300.0f);
                juce::Path band; band.addQuadrilateral (x, 0.0f, x + 46.0f, 0.0f, x - 84.0f, 340.0f, x - 130.0f, 340.0f);
                g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.0f), x - 60.0f, 0.0f, juce::Colours::white.withAlpha (0.10f), x + 10.0f, 0.0f, false));
                g.fillPath (band);
            }
            break;
        }
        case 3: // Toxic: linea de escaneo que baja por toda la ventana
        {
            const float y = fr (T * 0.2f) * H;
            g.setGradientFill (juce::ColourGradient (t.accent.withAlpha (0.0f), 0.0f, y - 68.0f, t.accent.withAlpha (0.16f), 0.0f, y, false));
            g.fillRect (0.0f, y - 68.0f, W, 68.0f);
            g.setColour (t.accent.brighter (0.3f).withAlpha (0.5f));
            g.fillRect (0.0f, y - 0.5f, W, 1.2f);
            break;
        }
        case 4: // Crystal: haz de luz prismatico
        {
            const float x = fr (T * 0.06f) * (W + 400.0f) - 200.0f;
            juce::Path band; band.addQuadrilateral (x, 0.0f, x + 110.0f, 0.0f, x - 20.0f, 340.0f, x - 130.0f, 340.0f);
            g.setGradientFill (juce::ColourGradient (t.accent3.withAlpha (0.0f), x - 40.0f, 0.0f, t.accent3.withAlpha (0.12f), x + 25.0f, 0.0f, false));
            g.fillPath (band);
            g.setGradientFill (juce::ColourGradient (t.accent2.withAlpha (0.10f), x + 25.0f, 0.0f, t.accent2.withAlpha (0.0f), x + 90.0f, 0.0f, false));
            g.fillPath (band);
            break;
        }
        case 5: // Frost: aurora helada en el borde superior
            for (int k = 0; k < 3; ++k)
            {
                const float cx = W * (0.18f + 0.32f * (float) k) + std::sin (T * 0.45f + (float) k * 2.0f) * 130.0f;
                g.setGradientFill (juce::ColourGradient ((k == 1 ? t.accent2 : t.accent3).withAlpha (t.light ? 0.30f : 0.20f), cx, 0.0f,
                                                         t.accent3.withAlpha (0.0f), cx + 190.0f, 30.0f, true));
                g.fillRect (0.0f, 0.0f, W, 80.0f);
            }
            break;
        case 6: // Crimson: calor que sube desde abajo
        {
            const float fl = 0.55f + 0.25f * std::sin (T * 5.0f) + 0.2f * std::sin (T * 9.3f + 1.0f);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff5a1a).withAlpha (0.26f * fl), 0.0f, H, juce::Colour (0xffff5a1a).withAlpha (0.0f), 0.0f, H - 125.0f, false));
            g.fillRect (0.0f, H - 130.0f, W, 130.0f);
            break;
        }
        default: break;
    }
}

void ReverseVerbAudioProcessorEditor::drawBackground (juce::Graphics& g)
{
    const auto& t = lookAndFeel.theme;
    const float w = (float) kW, h = (float) kH;
    const float scale = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const int pw = juce::jmax (1, (int) std::round (w * scale)), ph = juce::jmax (1, (int) std::round (h * scale));

    if (! bgCache.isValid() || bgCacheTheme != themeIndex || bgCacheW != pw)
    {
        bgCache = juce::Image (juce::Image::ARGB, pw, ph, true);
        juce::Graphics ig (bgCache);
        ig.addTransform (juce::AffineTransform::scale ((float) pw / w, (float) ph / h));

        ig.setGradientFill (juce::ColourGradient (t.bgTop, 0.0f, 0.0f, t.bgBottom, 0.0f, h, false));
        ig.fillAll();
        ig.setGradientFill (juce::ColourGradient (t.glowA.withAlpha (t.light ? 0.5f : 0.20f), w * 0.30f, 130.0f,
                                                  t.glowA.withAlpha (0.0f), w * 0.30f + 560.0f, 130.0f, true));
        ig.fillAll();
        ig.setGradientFill (juce::ColourGradient (t.glowB.withAlpha (t.light ? 0.25f : 0.12f), w * 0.95f, h * 0.75f,
                                                  t.glowB.withAlpha (0.0f), w * 0.95f - 460.0f, h * 0.75f, true));
        ig.fillAll();
        drawBackdrop (ig);

        bgCacheTheme = themeIndex;
        bgCacheW = pw;
    }

    g.drawImage (bgCache, 0, 0, kW, kH, 0, 0, pw, ph);
}

void ReverseVerbAudioProcessorEditor::paintCanvas (juce::Graphics& g)
{
    const auto& t = lookAndFeel.theme;
    const float w = (float) kW, h = (float) kH;

    // Fondo (guardado en una imagen: se dibuja una sola vez por theme/tamano)
    drawBackground (g);
    if (animLevel >= 2)
        drawAmbient (g);
    if (animLevel > 0)
        drawMotes (g);

    const auto clip = g.getClipBounds();
    const bool nearEdge = clip.getX() < 12 || clip.getY() < 12 || clip.getRight() > kW - 12 || clip.getBottom() > kH - 12;

    // Marco exterior de la ventana
    if (nearEdge)
    {
        auto shell = makePanelPath (juce::Rectangle<float> (0.0f, 0.0f, (float) kW, (float) kH).reduced (4.0f), t.cut * 1.3f, t.radius + 4.0f);
        g.setGradientFill (juce::ColourGradient (t.edgeA.withAlpha (0.12f), 0.0f, 0.0f, t.edgeB.withAlpha (0.12f), w, 0.0f, false));
        g.strokePath (shell, juce::PathStrokeType (6.0f));
        g.setGradientFill (juce::ColourGradient (t.edgeA.withAlpha (0.8f), 0.0f, 0.0f, t.edgeB.withAlpha (0.8f), w, h, false));
        g.strokePath (shell, juce::PathStrokeType (1.5f));
    }

    // Cabecera (solo si la zona a repintar la toca)
    if (clip.intersects (headerPanel.expanded (45)))
    {
    drawPanel (g, headerPanel);
    if (logoGlow > 0.02f && ! t.light)
    {
        const float cx = (float) headerPanel.getX() + 35.0f, cy = (float) headerPanel.getY() + 28.0f;
        g.setGradientFill (juce::ColourGradient (t.accent2.withAlpha (0.55f * logoGlow), cx, cy,
                                                 t.accent2.withAlpha (0.0f), cx + 40.0f, cy, true));
        g.fillEllipse (cx - 40.0f, cy - 40.0f, 80.0f, 80.0f);
    }
    drawLogo (g, (float) headerPanel.getX() + 18.0f, (float) headerPanel.getY() + 11.0f, 34.0f);

    const bool rift = (t.title == "RIFT");
    const float tx = (float) headerPanel.getX() + 66.0f;

    g.setGradientFill (juce::ColourGradient (t.light ? t.text : juce::Colours::white, tx, 0.0f,
                                             t.light ? t.accent : t.accent2.brighter (0.5f), tx + 220.0f, 0.0f, false));
    g.setFont (rvfont::make (rift ? 34.0f : 25.0f, true)
                   .withExtraKerningFactor (rift ? 0.22f : 0.06f));
    g.drawText (t.title, (int) tx, headerPanel.getY() + 4, 300, 34, juce::Justification::centredLeft);

    g.setColour (t.textDim);
    g.setFont (rvfont::make (10.0f, true).withExtraKerningFactor (0.28f));
    g.drawText (t.subtitle, (int) tx + 2, headerPanel.getY() + 35, 300, 14, juce::Justification::centredLeft);

    g.setColour (t.text.withAlpha (0.12f));
    g.drawVerticalLine ((int) tx + (rift ? 150 : 215), (float) headerPanel.getY() + 12.0f, (float) headerPanel.getBottom() - 12.0f);

    g.setColour (t.textDim);
    g.setFont (rvfont::make (8.5f, true).withExtraKerningFactor (0.25f));
    g.drawText (tr ("PRESET"), presetCaption, juce::Justification::centredLeft);
    g.drawText (tr ("THEME"), themeCaption, juce::Justification::centredLeft);
    }

    if (! clip.intersects (knobPanel.expanded (12).getUnion (stripPanel.expanded (12))))
        return;

    // Paneles
    drawPanel (g, knobPanel);
    if (! simpleMode)
        drawPanel (g, stripPanel);

    // Titulos de grupo y separadores
    g.setFont (rvfont::make (10.0f, true).withExtraKerningFactor (0.25f));
    auto title = [&] (juce::Rectangle<int> r, const juce::String& s)
    {
        g.setColour (t.textDim);
        g.drawText (s, r.getX(), r.getY(), r.getWidth(), 16, juce::Justification::centredLeft);
    };
    {
        g.setColour (t.textDim);
        g.setFont (rvfont::make (10.0f, true).withExtraKerningFactor (0.25f));
        g.drawText (tr ("MODE"), modeCaptionRect, juce::Justification::centredLeft);

        static const char* desc[3] = { "Reverse build-up into your sound",
                                       "Sound + effects + reverb tail",
                                       "Sound with effects only" };
        const int m = juce::jlimit (0, 2, (int) proc.apvts.getRawParameterValue ("mode")->load());
        g.setColour (t.text.withAlpha (0.65f));
        g.setFont (rvfont::make (12.0f, false).withExtraKerningFactor (0.03f));
        g.drawText (tr (desc[m]), modeDescRect, juce::Justification::centredRight);

        if (comboCaptionText.isNotEmpty())
        {
            g.setColour (t.textDim);
            g.setFont (rvfont::make (9.5f, true).withExtraKerningFactor (0.22f));
            g.drawText (tr (comboCaptionText), comboCaptionRect, juce::Justification::centredLeft);
        }

        g.setColour (t.text.withAlpha (0.10f));
        g.fillRect (outputDivider);
    }

    if (! simpleMode)
    {
        title (timingRect,  tr ("TIMING"));
        title (sourceRect,  tr ("SOURCE"));
        title (motionRect,  tr ("MOTION"));
        title (optionsRect, tr ("OPTIONS"));

        g.setColour (t.text.withAlpha (0.10f));
        for (auto* r : { &timingRect, &sourceRect, &motionRect })
            g.drawVerticalLine (r->getRight() + 8, (float) stripPanel.getY() + 14.0f, (float) stripPanel.getBottom() - 14.0f);
    }
}

void ReverseVerbAudioProcessorEditor::layoutContent()
{
    auto area = juce::Rectangle<int> (0, 0, kW, kH).reduced (18, 0);

    // Cabecera
    headerPanel = juce::Rectangle<int> (area.getX(), 12, area.getWidth(), 56);
    area.removeFromTop (74);
    {
        auto h = headerPanel.reduced (14, 0);
        auto row = h.withTrimmedTop (22).withHeight (26);

        if (simpleMode)
        {
            auto themeRect = row.removeFromRight (120);
            themeBox.setBounds (themeRect);
            themeCaption = juce::Rectangle<int> (themeRect.getX() + 6, headerPanel.getY() + 7, 80, 12);
            row.removeFromRight (4);
            themeStar.setBounds (row.removeFromRight (24).withSizeKeepingCentre (24, 24));
            row.removeFromRight (8);
        }
        else
        {
        loadButton.setBounds (row.removeFromRight (56).expanded (3, 3));
        row.removeFromRight (2);
        saveButton.setBounds (row.removeFromRight (56).expanded (3, 3));
        row.removeFromRight (14);

        auto themeRect = row.removeFromRight (100);
        themeBox.setBounds (themeRect);
        themeCaption = juce::Rectangle<int> (themeRect.getX() + 6, headerPanel.getY() + 7, 80, 12);
        row.removeFromRight (4);
        themeStar.setBounds (row.removeFromRight (24).withSizeKeepingCentre (24, 24));
        row.removeFromRight (8);
        }

        nextPreset.setBounds (row.removeFromRight (26).expanded (2, 3));
        row.removeFromRight (2);
        auto presetRect = row.removeFromRight (simpleMode ? 200 : 150);
        presetBox.setBounds (presetRect);
        presetCaption = juce::Rectangle<int> (presetRect.getX() + 6, headerPanel.getY() + 7, 80, 12);
        row.removeFromRight (2);
        prevPreset.setBounds (row.removeFromRight (26).expanded (2, 3));
        row.removeFromRight (12);
        if (simpleMode) { /* A/B oculto */ } else {
        abB.setBounds (row.removeFromRight (26).expanded (2, 3));
        row.removeFromRight (1);
        abA.setBounds (row.removeFromRight (26).expanded (2, 3));
        }
    }

    // Capturas y forma de onda
    captureView.setBounds (area.removeFromTop (78));
    area.removeFromTop (8);
    auto wavePanel = area.removeFromTop (172);
    waveform.setBounds (wavePanel);
    waveFx.setBounds (wavePanel);
    timeLabel.setBounds (wavePanel.getX() + 200, wavePanel.getY() + 10, wavePanel.getWidth() - 236, 16);

    area.removeFromTop (12);

    // Laboratorio de efectos: modo, pestañas y perillas de cada pagina
    knobPanel = area.removeFromTop (simpleMode ? 194 : 232);
    {
        auto k = knobPanel.reduced (14, 10);
        inMeter.setBounds (k.removeFromLeft (30));
        k.removeFromLeft (6);
        outMeter.setBounds (k.removeFromRight (30));
        k.removeFromRight (6);

        auto row1 = k.removeFromTop (26);
        modeCaptionRect = row1.removeFromLeft (52);
        for (auto& p : modePills)
        {
            p.setBounds (row1.removeFromLeft (108));
            row1.removeFromLeft (6);
        }
        aiToggle.setBounds (row1.removeFromRight (132));
        row1.removeFromRight (8);
        row1.removeFromLeft (10);
        modeDescRect = row1;

        if (simpleMode)
        {
            k.removeFromTop (8);
        }
        else
        {
        k.removeFromTop (6);
        auto row2 = k.removeFromTop (26);
        const int tabW = (row2.getWidth() - 7 * 4) / 8;
        for (int i = 0; i < 8; ++i)
        {
            tabButtons[i].setBounds (row2.removeFromLeft (tabW));
            row2.removeFromLeft (4);
        }

        k.removeFromTop (8);
        }

        auto outCell = k.removeFromRight (96);
        outputSlider.setBounds (outCell.withTrimmedTop (24).withTrimmedBottom (8));
        k.removeFromRight (6);
        outputDivider = juce::Rectangle<int> (k.getRight() + 2, k.getY() + 4, 1, k.getHeight() - 8);
        contentArea = k;

        layoutPage();
    }

    area.removeFromTop (12);

    // Franja de controles
    stripPanel = simpleMode ? juce::Rectangle<int>() : area.removeFromTop (92);
    if (! simpleMode)
    {
        auto s = stripPanel.reduced (16, 8);
        const int gap = 16;
        timingRect = s.removeFromLeft (340);  s.removeFromLeft (gap);
        sourceRect = s.removeFromLeft (170);  s.removeFromLeft (gap);
        motionRect = s.removeFromLeft (96);   s.removeFromLeft (gap);
        optionsRect = s;

        auto content = [] (juce::Rectangle<int> r)
        {
            r.removeFromTop (22);
            return r;
        };

        auto row = content (timingRect).withHeight (30);
        bpmAutoToggle.setBounds (row.removeFromLeft (112));
        row.removeFromLeft (6);
        bpmSlider.setBounds (row.removeFromLeft (64));
        row.removeFromLeft (6);
        sigBox.setBounds (row.removeFromLeft (64));
        row.removeFromLeft (6);
        lengthBox.setBounds (row.removeFromLeft (82));

        auto row2 = content (sourceRect).withHeight (30);
        vocalPill.setBounds (row2.removeFromLeft (82).expanded (3, 0));
        row2.removeFromLeft (6);
        instrPill.setBounds (row2.removeFromLeft (82).expanded (3, 0));

        tremBox.setBounds (content (motionRect).withHeight (30));

        auto row4 = content (optionsRect);
        dryToggle.setBounds  (row4.removeFromTop (26));
        row4.removeFromTop (4);
        autoToggle.setBounds (row4.removeFromTop (26));
    }

    if (! simpleMode)
        area.removeFromTop (12);

    // Acciones
    auto actions = area.removeFromTop (54);
    if (simpleMode)
    {
        captureButton.setBounds (actions.removeFromLeft (156));
        actions.removeFromLeft (6);
        clearButton.setBounds (actions.removeFromLeft (96));
        actions.removeFromLeft (6);
        previewButton.setBounds (actions.removeFromLeft (140));
        actions.removeFromLeft (6);
        exportButton.setBounds (actions.removeFromLeft (140));
        actions.removeFromLeft (6);
        dragZone.setBounds (actions);
    }
    else
    {
        captureButton.setBounds (actions.removeFromLeft (128));
        actions.removeFromLeft (4);
        clearButton.setBounds (actions.removeFromLeft (76));
        actions.removeFromLeft (6);
        playButton.setBounds (actions.removeFromLeft (100));
        actions.removeFromLeft (6);
        previewButton.setBounds (actions.removeFromLeft (122));
        actions.removeFromLeft (2);
        loopButton.setBounds (actions.removeFromLeft (64));
        actions.removeFromLeft (4);
        exportButton.setBounds (actions.removeFromLeft (134));
        actions.removeFromLeft (6);
        dragZone.setBounds (actions);
    }

    area.removeFromTop (6);
    {
        auto statusRow = area.removeFromTop (22);
        languageBox.setBounds (statusRow.removeFromRight (104));
        statusRow.removeFromRight (6);
        animBox.setBounds (statusRow.removeFromRight (136));
        statusRow.removeFromRight (6);
        sizeButton.setBounds (statusRow.removeFromRight (64));
        statusRow.removeFromRight (6);
        tutorialButton.setBounds (statusRow.removeFromRight (28));
        statusRow.removeFromRight (6);
        aboutButton.setBounds (statusRow.removeFromRight (28));
        statusRow.removeFromRight (10);
        advancedBtn.setBounds (statusRow.removeFromRight (92));
        statusRow.removeFromRight (2);
        simpleBtn.setBounds (statusRow.removeFromRight (74));
        statusRow.removeFromRight (8);
        fpsButton.setBounds (statusRow.removeFromLeft (74));
        statusRow.removeFromLeft (8);
        statusLabel.setBounds (statusRow.reduced (4, 0));
    }

    dropOverlay.setBounds (captureView.getBounds().getUnion (waveform.getBounds()));
}

// ------------------------------------------------------------------
// Idioma: vuelve a escribir todos los textos y ayudas
// ------------------------------------------------------------------
void ReverseVerbAudioProcessorEditor::applyLanguage()
{
    captureButton.setButtonText (tr ("CAPTURE"));
    clearButton.setButtonText   (tr ("CLEAR"));
    simpleBtn.setButtonText     (tr ("SIMPLE"));
    advancedBtn.setButtonText   (tr ("ADVANCED"));
    playButton.setButtonText    (tr ("PLAY"));
    previewButton.setButtonText (tr ("PREVIEW"));
    exportButton.setButtonText  (tr ("EXPORT WAV"));
    loopButton.setButtonText    (tr ("LOOP"));
    saveButton.setButtonText    (tr ("SAVE"));
    loadButton.setButtonText    (tr ("LOAD"));
    vocalPill.setButtonText     (tr ("VOCAL"));
    instrPill.setButtonText     (tr ("INSTRUMENT"));
    autoToggle.setButtonText    (tr ("Auto capture"));
    dryToggle.setButtonText     (tr ("Include original"));
    aiToggle.setButtonText      (tr ("AI ENHANCE"));
    fxOn[0].setButtonText (tr ("REVERB ON"));
    for (auto& t : fxOn)
    {
        if (&t != &fxOn[0]) t.setButtonText (tr ("EFFECT ON"));
        t.setTooltip (tr ("EFFECT ON/OFF: Switch this whole tab's effect off to hear only the reverb (or the other effects). For the reverb itself: OFF = Riser becomes your sound played backwards, Throw has no tail."));
    }
    bpmAutoToggle.setButtonText (tr ("Tempo sync"));

    static const char* modeNames[3] = { "RISER", "THROW", "PROCESSED" };
    for (int i = 0; i < 3; ++i)
        modePills[i].setButtonText (tr (modeNames[i]));

    static const char* knobNames[9] = { "SIZE", "TONE", "WIDTH", "CURVE", "FADE IN", "GAP", "LOW CUT", "DEPTH", "OUTPUT" };
    for (int i = 0; i < 9; ++i)
        knobLabels[i]->setText (tr (knobNames[i]), juce::dontSendNotification);

    for (auto& k : fxKnobs)
        k->l.setText (tr (k->en), juce::dontSendNotification);

    presetBox.setTextWhenNothingSelected (tr ("Choose preset..."));

    {
        const int presetSel = presetBox.getSelectedItemIndex();
        fillPresetBox();
        presetBox.setSelectedItemIndex (presetSel, juce::dontSendNotification);
    }

    for (auto& cb : choiceBoxes)
    {
        const int sel = cb.first->getSelectedId();
        cb.first->clear (juce::dontSendNotification);
        for (int i = 0; i < cb.second.size(); ++i)
            cb.first->addItem (tr (cb.second[i]), i + 1);
        cb.first->setSelectedId (sel, juce::dontSendNotification);
    }

    static const char* tabNames[8] = { "SPACE", "RISER", "PITCH", "DIST", "MOD", "FILTER", "TIME", "DELAY" };
    for (int i = 0; i < 8; ++i)
        tabButtons[i].setButtonText (tr (tabNames[i]));
    tabActiveMask = -1;

    tutorial.refreshTexts();
    statusMessage = {};

    {
        simpleBtn.setTooltip (tr ("SIMPLE: The easy view with only the essentials."));
        advancedBtn.setTooltip (tr ("ADVANCED: Every control: tabs, pitch, distortion, filter, delay, tempo and more."));
        clearButton.setTooltip (tr ("CLEAR: Deletes the captured sound and the result so you can start over."));
        captureButton.setTooltip (tr ("CAPTURE: Click it, then press PLAY in your DAW from the start. It records by itself and stops when you stop. Or drop an audio file here."));
        playButton.setTooltip (tr ("PLAY: Listen to your captured sound."));
        previewButton.setTooltip (tr ("PREVIEW: Listen to the finished effect."));
        loopButton.setTooltip (tr ("LOOP: Repeats the preview while you tweak."));
        exportButton.setTooltip (tr ("EXPORT WAV: Saves the effect as an audio file."));
        dragZone.setTooltip (tr ("DRAG TO DAW: Drag from here into your playlist."));
        abA.setTooltip (tr ("A / B: Two versions to compare."));
        abB.setTooltip (tr ("A / B: Starts as a copy of A. Compare both."));
        presetBox.setTooltip (tr ("PRESET: Ready-made sounds. Pick one, then tweak it."));
        prevPreset.setTooltip (tr ("Previous preset."));
        nextPreset.setTooltip (tr ("Next preset."));
        themeBox.setTooltip (tr ("THEME: Changes the look. The sound stays the same."));
        themeStar.setTooltip (tr ("FAVORITE THEME: Click the star to make this theme the one every new RIFT opens with. Click again to undo."));
        saveButton.setTooltip (tr ("SAVE: Keep this sound as your own preset."));
        loadButton.setTooltip (tr ("MY PRESETS: Open, organize or delete your presets."));
        captureView.setTooltip (tr ("YOUR AUDIO: Drag to choose the part to use. Double-click = all."));
        waveform.setTooltip (tr ("RESULT: What you hear in Preview and in the export."));
        inMeter.setTooltip (tr ("IN: Level of the incoming sound."));
        outMeter.setTooltip (tr ("OUT: Level of the effect. Avoid the red."));
        modePills[0].setTooltip (tr ("RISER: Builds up into your sound, like a swell."));
        modePills[1].setTooltip (tr ("THROW: Your sound, then a reverb tail and echoes."));
        modePills[2].setTooltip (tr ("PROCESSED: Your sound with effects only, no tail."));
        sizeSlider.setTooltip (tr ("SIZE: Room size. Low = short, tight rise at the end; high = big hall, fuller and earlier rise."));
        toneSlider.setTooltip (tr ("TONE: Reverb color. Low = dark, high = bright."));
        widthSlider.setTooltip (tr ("WIDTH: Stereo spread. 0% = centered."));
        curveSlider.setTooltip (tr ("CURVE: How the riser grows. Low = slow start."));
        fadeSlider.setTooltip (tr ("FADE IN: Softer start for the riser."));
        gapSlider.setTooltip (tr ("GAP: Tiny silence right before your sound enters."));
        lowcutSlider.setTooltip (tr ("LOW CUT: Removes bass from the reverb."));
        depthSlider.setTooltip (tr ("DEPTH: Strength of the pulse (see MOTION)."));
        outputSlider.setTooltip (tr ("OUTPUT: Final volume of the effect."));
        lengthBox.setTooltip (tr ("LENGTH: Duration, as a part of a bar."));
        tremBox.setTooltip (tr ("MOTION: Makes the riser pulse with the music."));
        bpmAutoToggle.setTooltip (tr ("TEMPO SYNC: On = uses your DAW's tempo."));
        bpmSlider.setTooltip (tr ("BPM: Tempo used when Sync is off."));
        sigBox.setTooltip (tr ("TIME SIGNATURE: 4/4 is the most common."));
        vocalPill.setTooltip (tr ("VOCAL: For voices. Cuts sub-bass, keeps the voice natural."));
        instrPill.setTooltip (tr ("INSTRUMENT: For drums, 808s and one-shots."));
        dryToggle.setTooltip (tr ("INCLUDE ORIGINAL: Also puts your sound after the riser in the file you drag. Off = the file is only the riser (you always hear both)."));
        aiToggle.setTooltip (tr ("AI ENHANCE: Optional. ON = the AI listens to your sound (voice or instrument, rhythm, brightness, attack, pitch) and to what you want to do, then adjusts every effect so it blends smoothly, cleans noise, \"s\" and breaths from the effect, and checks the result. OFF = no AI is used."));
        autoToggle.setTooltip (tr ("AUTO CAPTURE: Records when you press play in your DAW."));
        tabButtons[0].setTooltip (tr ("SPACE: The reverb (the room)."));
        tabButtons[1].setTooltip (tr ("RISER: Shapes the build-up (Riser mode)."));
        tabButtons[2].setTooltip (tr ("PITCH: Change the note or voice, add harmonies."));
        tabButtons[3].setTooltip (tr ("DIST: Adds grit and aggression."));
        tabButtons[4].setTooltip (tr ("MOD: Flanger, chorus, robot voice, auto-pan."));
        tabButtons[5].setTooltip (tr ("FILTER: Cuts highs or lows, or sweeps them."));
        tabButtons[6].setTooltip (tr ("TIME: Reverse, tape stop and stutter tricks."));
        tabButtons[7].setTooltip (tr ("DELAY: Echoes in time with your tempo."));
        for (auto& k : fxKnobs)
        {
            const auto& id = k->id;
            if (id == "rvbmix") k->s.setTooltip (tr ("REVERB MIX: How much reverb you hear (Riser build-up or Throw tail). 0 = almost none, 100 = a lot."));
            if (id == "pitch") k->s.setTooltip (tr ("PITCH: +12 = one octave up, -12 = one octave down."));
            if (id == "formant") k->s.setTooltip (tr ("FORMANT: Negative = deeper voice, positive = smaller voice."));
            if (id == "harmmix") k->s.setTooltip (tr ("HARM MIX: Volume of the harmony voices."));
            if (id == "drive") k->s.setTooltip (tr ("DRIVE: How hard it is pushed. More = dirtier."));
            if (id == "disttone") k->s.setTooltip (tr ("TONE: Smooth (low) to harsh (high)."));
            if (id == "distmix") k->s.setTooltip (tr ("MIX: Clean (0%) to fully distorted (100%)."));
            if (id == "modamt") k->s.setTooltip (tr ("AMOUNT: Strength of the effect."));
            if (id == "modrate") k->s.setTooltip (tr ("RATE: Speed of the movement. In Robot: voice tone."));
            if (id == "cutoff") k->s.setTooltip (tr ("CUTOFF: Filter frequency. In Telephone it is the center; in Sweeps, lower = more extreme sweep."));
            if (id == "reso") k->s.setTooltip (tr ("RESONANCE: A whistle at the cutoff. Can get loud."));
            if (id == "timeamt") k->s.setTooltip (tr ("AMOUNT: How much of the sound is affected (from the end). In Riser mode it acts on the riser."));
            if (id == "delfb") k->s.setTooltip (tr ("FEEDBACK: How many times the echo repeats."));
            if (id == "delmix") k->s.setTooltip (tr ("MIX: Volume of the echoes."));
            if (id == "deltone") k->s.setTooltip (tr ("TONE: Darker echoes sit further back."));
        }
        for (auto& cb : fxCombos)
        {
            const auto& cap = cb->caption;
            if (cap == "HARMONY") cb->c.setTooltip (tr ("HARMONY: Adds voices on top: octaves, 5ths, thirds, stack."));
            if (cap == "DISTORTION") cb->c.setTooltip (tr ("DISTORTION: Soft = warm, Trap = gritty, Crush = lo-fi."));
            if (cap == "MODULATION") cb->c.setTooltip (tr ("MODULATION: Flanger, Chorus, Robot or Auto-Pan."));
            if (cap == "FILTER") cb->c.setTooltip (tr ("FILTER: Low / High pass, Telephone or Sweeps."));
            if (cap == "TIME FX") cb->c.setTooltip (tr ("TIME FX: Reverse, Tape Stop / Start, Stutter."));
            if (cap == "DELAY") cb->c.setTooltip (tr ("DELAY: Throw = end-of-sound echoes. Ping-Pong = left / right."));
        }
            languageBox.setTooltip (tr ("Language: choose English or Spanish."));
        tutorialButton.setTooltip (tr ("TUTORIAL: Replay the quick tour."));
        aboutButton.setTooltip (tr ("ABOUT: Version and credits."));
        fpsButton.setTooltip (tr ("FPS: Show the real frames per second the plugin interface is running at, live."));
        sizeButton.setTooltip (tr ("SIZE: Choose the plugin window size. You can also drag the bottom-right corner."));
        animBox.setTooltip (tr ("ANIMATIONS: the infinity symbol = unlimited FPS (as smooth as your monitor allows, uses more CPU). 60 or 30 FPS = capped smoothness. Off = no animations (best for older PCs)."));
        animBox.changeItemText (1, juce::String (juce::CharPointer_UTF8 ("Anim: \xe2\x88\x9e FPS")));
        animBox.changeItemText (2, tr ("Anim: 60 FPS"));
        animBox.changeItemText (3, tr ("Anim: 30 FPS"));
        animBox.changeItemText (4, tr ("Anim: Off"));
        animBox.setSelectedId (animBoxId(), juce::dontSendNotification);
    }

    canvas.repaint();
    repaint();
}

void ReverseVerbAudioProcessorEditor::startTutorial()
{
    tutorial.steps = mainSteps;
    tutorial.showLanguage = true;
    tutorial.lastLabel = "LET'S GO";
    tutorial.onClose = [] { writeSetting ("tutorialSeen", "1"); };
    tutorial.setBounds (0, 0, kW, kH);
    tutorial.start();
}

void ReverseVerbAudioProcessorEditor::updateThemeStar()
{
    themeStar.colour = getTheme (themeIndex).accent;
    themeStar.filled = readSetting ("defaultTheme", "0").getIntValue() == themeIndex;
    themeStar.repaint();
}

void ReverseVerbAudioProcessorEditor::showAbout()
{
    aboutTitle = "RIFT";
    aboutBody = juce::String ("RIFT by @Jeeybi.flp\n")
              + tr ("Version") + " " + JucePlugin_VersionString + "\n\n"
              + tr ("Reverse reverb riser and creative FX lab.") + "\n\n"
              + tr ("Includes RNNoise (BSD-3) and the Inter font (SIL OFL).") + "\n"
              + juce::String (juce::CharPointer_UTF8 ("\xc2\xa9 2026 @Jeeybi.flp. ")) + tr ("All rights reserved.");

    tutorial.steps = { { aboutTitle.toRawUTF8(), aboutBody.toRawUTF8(), nullptr } };
    tutorial.showLanguage = false;
    tutorial.lastLabel = "CLOSE";
    tutorial.onClose = [this] { tutorial.lastLabel = "LET'S GO"; };
    tutorial.setBounds (0, 0, kW, kH);
    tutorial.start();
}

void ReverseVerbAudioProcessorEditor::startAdvancedTutorial()
{
    tutorial.steps = advSteps;
    tutorial.showLanguage = false;
    tutorial.lastLabel = "LET'S GO";
    tutorial.onClose = [] { writeSetting ("advTutorialSeen", "1"); };
    tutorial.setBounds (0, 0, kW, kH);
    tutorial.start();
}

// ------------------------------------------------------------------
// Intro y mini tutorial
// ------------------------------------------------------------------
TutorialOverlay::TutorialOverlay()
{
    for (auto* b : { &nextBtn, &backBtn, &skipBtn, &enBtn, &esBtn })
        addAndMakeVisible (b);

    enBtn.setButtonText ("ENGLISH");
    esBtn.setButtonText (juce::String::fromUTF8 ("ESPA\303\221OL"));

    nextBtn.onClick = [this] { if (index >= (int) steps.size() - 1) finish(); else go (index + 1); };
    backBtn.onClick = [this] { go (index - 1); };
    skipBtn.onClick = [this] { finish(); };
    enBtn.onClick   = [this] { if (onLanguage) onLanguage (0); };
    esBtn.onClick   = [this] { if (onLanguage) onLanguage (1); };

    nextBtn.setToggleState (true, juce::dontSendNotification);
    setVisible (false);
}

void TutorialOverlay::start()
{
    setVisible (true);
    toFront (true);
    go (0);
    startTimerHz (30);
}

void TutorialOverlay::finish()
{
    stopTimer();
    setVisible (false);

    if (onClose)
        onClose();
}

void TutorialOverlay::timerCallback()
{
    anim = juce::jmin (1.0f, anim + 0.09f);
    ++tick;
    repaint();
}

juce::Rectangle<int> TutorialOverlay::getTarget() const
{
    if (index >= 0 && index < (int) steps.size() && steps[(size_t) index].target)
        return steps[(size_t) index].target();

    return {};
}

void TutorialOverlay::refreshTexts()
{
    if (! steps.empty())
        go (index);       // recalcula el tamano de la tarjeta (el texto cambia con el idioma)
}

static juce::TextLayout makeTutorialBody (const juce::String& text, float width, bool centred, juce::Colour col)
{
    juce::AttributedString a;
    a.setJustification (centred ? juce::Justification::centredTop : juce::Justification::topLeft);
    a.setWordWrap (juce::AttributedString::byWord);
    a.setLineSpacing (5.0f);
    a.append (text, rvfont::make (centred ? 16.0f : 15.5f, false), col);
    juce::TextLayout l;
    l.createLayout (a, width);
    return l;
}

void TutorialOverlay::go (int newIndex)
{
    if (steps.empty())
        return;

    index = juce::jlimit (0, (int) steps.size() - 1, newIndex);
    anim = 0.0f;

    const bool first = index == 0;
    const bool last = index == (int) steps.size() - 1;
    const bool centred = first || last;

    const int cw = centred ? 460 : 410;
    const float bodyW = (float) (centred ? cw - 68 : cw - 40);
    const int bodyH = (int) std::ceil (makeTutorialBody (tr (juce::String::fromUTF8 (steps[(size_t) index].body)), bodyW, centred, juce::Colours::white).getHeight());
    const int ch = first ? juce::jmax (showLanguage ? 306 : 236, 122 + bodyH + (showLanguage ? 104 : 66))
                         : (last ? juce::jmax (270, 122 + bodyH + 66)
                                 : juce::jmax (166, 46 + bodyH + 64));
    const auto t = getTarget();

    if (t.isEmpty())
    {
        card = juce::Rectangle<int> (cw, ch).withCentre (getLocalBounds().getCentre());
    }
    else
    {
        const int x = juce::jlimit (14, juce::jmax (14, getWidth() - cw - 14), t.getCentreX() - cw / 2);
        int y = t.getCentreY() < getHeight() / 2 ? t.getBottom() + 18 : t.getY() - ch - 18;
        y = juce::jlimit (10, juce::jmax (10, getHeight() - ch - 10), y);
        card = juce::Rectangle<int> (x, y, cw, ch);
    }

    const int by = card.getBottom() - 48;
    skipBtn.setBounds (card.getX() + 16, by, 96, 32);
    nextBtn.setBounds (card.getRight() - 16 - 118, by, 118, 32);
    backBtn.setBounds (nextBtn.getX() - 8 - 92, by, 92, 32);

    nextBtn.setButtonText (last ? tr (lastLabel) : tr ("NEXT"));
    backBtn.setButtonText (tr ("BACK"));
    skipBtn.setButtonText (tr ("SKIP"));
    enBtn.setToggleState (i18n::getLang() == 0, juce::dontSendNotification);
    esBtn.setToggleState (i18n::getLang() == 1, juce::dontSendNotification);

    backBtn.setVisible (index > 0);
    skipBtn.setVisible (! last);
    enBtn.setVisible (first && showLanguage);
    esBtn.setVisible (first && showLanguage);
    enBtn.setBounds (card.getCentreX() - 8 - 120, by - 46, 120, 30);
    esBtn.setBounds (card.getCentreX() + 8, by - 46, 120, 30);

    repaint();
}

void TutorialOverlay::resized()
{
    if (isVisible())
        go (index);
}

void TutorialOverlay::paint (juce::Graphics& g)
{
    if (theme == nullptr || steps.empty())
        return;

    const auto& th = *theme;
    const float ease = 1.0f - std::pow (1.0f - juce::jlimit (0.0f, 1.0f, anim), 3.0f);
    const float pulse = 0.5f + 0.5f * std::sin ((float) tick * 0.16f);
    const auto t = getTarget();

    // Fondo oscuro con un hueco sobre lo que se explica
    juce::Path dim;
    dim.addRectangle (getLocalBounds().toFloat());
    juce::Rectangle<float> hole;

    if (! t.isEmpty())
    {
        hole = t.toFloat().expanded (8.0f);
        dim.addRoundedRectangle (hole, 13.0f);
        dim.setUsingNonZeroWinding (false);
    }

    g.setColour (juce::Colours::black.withAlpha (0.76f * ease));
    g.fillPath (dim);

    if (! t.isEmpty())
    {
        g.setColour (th.accent.withAlpha ((0.12f + 0.16f * pulse) * ease));
        g.drawRoundedRectangle (hole.expanded (4.0f), 16.0f, 6.0f);
        g.setColour (th.accent2.withAlpha ((0.6f + 0.35f * pulse) * ease));
        g.drawRoundedRectangle (hole, 13.0f, 2.2f);
    }

    // Tarjeta
    const auto& st = steps[(size_t) index];
    const bool first = index == 0;
    const bool last = index == (int) steps.size() - 1;
    const bool centred = first || last;

    g.beginTransparencyLayer (ease);
    g.saveState();
    g.setOrigin (0, (int) std::round ((1.0f - ease) * 12.0f));

    auto path = makePanelPath (card.toFloat(), th.cut * 0.8f, 14.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillPath (path, juce::AffineTransform::translation (0.0f, 6.0f));
    g.setColour (th.popupBg);
    g.fillPath (path);
    g.setGradientFill (juce::ColourGradient (th.edgeA.withAlpha (0.95f), (float) card.getX(), (float) card.getY(),
                                             th.edgeB.withAlpha (0.95f), (float) card.getRight(), (float) card.getBottom(), false));
    g.strokePath (path, juce::PathStrokeType (1.6f));

    const auto titleCol = th.light ? th.accent2.brighter (0.6f) : th.accent2.brighter (0.5f);

    if (centred)
    {
        if (drawLogo)
            drawLogo (g, (float) card.getCentreX() - 28.0f, (float) card.getY() + 16.0f, 56.0f);

        g.setColour (titleCol);
        g.setFont (rvfont::make (24.0f, true).withExtraKerningFactor (0.08f));
        g.drawText (tr (juce::String::fromUTF8 (st.title)), card.getX() + 16, card.getY() + 86, card.getWidth() - 32, 32, juce::Justification::centred);

        makeTutorialBody (tr (juce::String::fromUTF8 (st.body)), (float) (card.getWidth() - 68), true, juce::Colours::white.withAlpha (0.93f))
            .draw (g, juce::Rectangle<float> ((float) card.getX() + 34.0f, (float) card.getY() + 122.0f,
                                              (float) card.getWidth() - 68.0f, (float) card.getHeight() - 122.0f));
    }
    else
    {
        g.setColour (titleCol);
        g.setFont (rvfont::make (17.0f, true).withExtraKerningFactor (0.04f));
        g.drawText (tr (juce::String::fromUTF8 (st.title)), card.getX() + 20, card.getY() + 14, card.getWidth() - 120, 24, juce::Justification::centredLeft);

        g.setColour (th.textDim);
        g.setFont (rvfont::make (11.0f, true).withExtraKerningFactor (0.1f));
        g.drawText (tr ("Step") + " " + juce::String (index) + " / " + juce::String ((int) steps.size() - 2),
                    card.getRight() - 110, card.getY() + 16, 92, 18, juce::Justification::centredRight);

        makeTutorialBody (tr (juce::String::fromUTF8 (st.body)), (float) (card.getWidth() - 40), false, juce::Colours::white.withAlpha (0.93f))
            .draw (g, juce::Rectangle<float> ((float) card.getX() + 20.0f, (float) card.getY() + 46.0f,
                                              (float) card.getWidth() - 40.0f, (float) card.getHeight() - 46.0f));
    }

    g.restoreState();
    g.endTransparencyLayer();
}

void ReverseVerbAudioProcessorEditor::setPage (int page)
{
    currentPage = juce::jlimit (0, 7, page);
    layoutPage();
    canvas.repaint();
}

void ReverseVerbAudioProcessorEditor::layoutPage()
{
    if (simpleMode)
    {
        layoutSimplePage();
        return;
    }

    static const int oldPages[9] = { 0, 0, 0, 1, 1, 1, 0, 1, -1 };   // size tone width curve fade gap lowcut depth output

    struct Item { juce::Slider* s; };
    std::vector<juce::Slider*> shown;

    for (int i = 0; i < 8; ++i)
        tabButtons[i].setToggleState (i == currentPage, juce::dontSendNotification);

    for (int i = 0; i < 9; ++i)
    {
        if (oldPages[i] < 0)
            continue;

        const bool on = oldPages[i] == currentPage;
        knobs[i]->setVisible (on);
        if (on) shown.push_back (knobs[i]);
    }

    for (auto& k : fxKnobs)
    {
        const bool on = k->page == currentPage || (k->id == "rvbmix" && currentPage == 1);
        k->s.setVisible (on);
        if (on) shown.push_back (&k->s);
    }

    // Interruptor ON/OFF de cada efecto (pestanas PITCH..DELAY)
    const int fxIdx = currentPage < 2 ? 0 : currentPage - 1;       // 0 = reverb (SPACE y RISER)
    for (int i = 0; i < 7; ++i)
        fxOn[i].setVisible (i == fxIdx);
    const bool fxEnabled = fxOn[fxIdx].getToggleState();

    auto c = contentArea;
    int x = c.getX();
    fxOn[fxIdx].setBounds (c.getX() + 2, c.getY() + 2, 150, 22);
    if (currentPage < 2)
        x += 150;                       // deja sitio al interruptor de la reverb
    comboCaptionText = {};
    comboCaptionRect = {};

    for (auto& cb : fxCombos)
    {
        const bool on = cb->page == currentPage;
        cb->c.setVisible (on);

        if (on)
        {
            const int cy = c.getY() + 46;
            cb->c.setBounds (x, cy, 150, 30);
            comboCaptionRect = juce::Rectangle<int> (x + 2, cy - 17, 150, 14);
            comboCaptionText = cb->caption;
            x += 150 + 22;
        }
    }

    const int n = (int) shown.size();
    const int cellW = juce::jmin (106, (c.getRight() - x) / juce::jmax (1, n));

    for (auto* s : shown)
    {
        s->setBounds (juce::Rectangle<int> (x, c.getY() + 24, cellW, c.getHeight() - 24 - 6).reduced (1, 0));
        x += cellW;
    }

    // Efecto apagado: sus controles se ven atenuados
    if (currentPage >= 2)
    {
        for (auto* s : shown) s->setAlpha (fxEnabled ? 1.0f : 0.35f);
        for (auto& cb : fxCombos) if (cb->page == currentPage) cb->c.setAlpha (fxEnabled ? 1.0f : 0.35f);
    }
    else
        for (auto& cb : fxCombos) cb->c.setAlpha (1.0f);
}

void ReverseVerbAudioProcessorEditor::layoutSimplePage()
{
    // Modo sencillo: solo lo esencial (tamano, timbre, ancho, mezcla, duracion y original)
    for (auto& t : fxOn) t.setVisible (false);
    for (int i = 0; i < 9; ++i)
        if (i != 8)
            knobs[i]->setVisible (i <= 2);

    std::vector<juce::Slider*> shown { knobs[0], knobs[1], knobs[2] };

    for (auto& k : fxKnobs)
    {
        const bool on = k->id == "rvbmix";
        k->s.setVisible (on);
        if (on) shown.push_back (&k->s);
    }

    for (auto& cb : fxCombos)
        cb->c.setVisible (false);

    auto c = contentArea;
    int x = c.getX() + 4;
    const int cy = c.getY() + 40;
    lengthBox.setBounds (x, cy, 150, 30);
    comboCaptionRect = juce::Rectangle<int> (x + 2, cy - 17, 150, 14);
    comboCaptionText = "LENGTH";
    dryToggle.setBounds (x - 2, cy + 44, 160, 26);
    x += 150 + 26;

    const int n = (int) shown.size();
    const int cellW = juce::jmin (112, (c.getRight() - x) / juce::jmax (1, n));

    for (auto* s : shown)
    {
        s->setBounds (juce::Rectangle<int> (x, c.getY() + 14, cellW, c.getHeight() - 14 - 4).reduced (1, 0));
        x += cellW;
    }
}

void ReverseVerbAudioProcessorEditor::applyModeVisibility()
{
    const bool adv = ! simpleMode;

    for (auto* c : std::initializer_list<juce::Component*> { &abA, &abB, &saveButton, &loadButton,
                                                              &playButton, &loopButton, &bpmAutoToggle, &bpmSlider,
                                                              &sigBox, &vocalPill, &instrPill, &tremBox, &autoToggle })
        c->setVisible (adv);

    themeBox.setVisible (true);

    for (auto& t : tabButtons)
        t.setVisible (adv);

    if (adv)
    {
        lengthBox.setVisible (true);
        dryToggle.setVisible (true);
    }
    else
    {
        lengthBox.setVisible (true);
        dryToggle.setVisible (true);
    }

    simpleBtn.setToggleState (simpleMode, juce::dontSendNotification);
    advancedBtn.setToggleState (! simpleMode, juce::dontSendNotification);
    layoutPage();
}

void ReverseVerbAudioProcessorEditor::setSimpleMode (bool simple, bool resizeWindow)
{
    if (simpleMode == simple && resizeWindow)
        return;

    simpleMode = simple;
    kH = simple ? kHSimple : kHAdvanced;
    writeSetting ("uiMode", simple ? "simple" : "advanced");

    if (resizeWindow)
    {
        const int w = getWidth();
        setResizeLimits (560, (int) std::round (560.0 * kH / kW), 1350, (int) std::round (1350.0 * kH / kW));
        getConstrainer()->setFixedAspectRatio ((double) kW / (double) kH);
        setSize (w, (int) std::round ((double) w * (double) kH / (double) kW));
    }

    tutorial.setBounds (0, 0, kW, kH);
    layoutContent();
    applyModeVisibility();
    updateModeDimming();
    canvas.repaint();
}

void ReverseVerbAudioProcessorEditor::updateModeDimming()
{
    const int mode = (int) proc.apvts.getRawParameterValue ("mode")->load();

    auto dim = [] (juce::Component& comp, bool on) { comp.setAlpha (on ? 1.0f : 0.35f); };

    const bool spaceOn = proc.apvts.getRawParameterValue ("spaceon")->load() > 0.5f;
    const bool riser = mode == 0, thr = mode == 1, reverbUsed = mode != 2 && spaceOn;

    for (auto* s : { &curveSlider, &fadeSlider, &gapSlider, &depthSlider })
        dim (*s, riser);
    for (auto* l : { &curveLabel, &fadeLabel, &gapLabel, &depthLabel })
        dim (*l, riser);
    for (auto* s : { &sizeSlider, &toneSlider, &widthSlider, &lowcutSlider })
        dim (*s, reverbUsed);
    for (auto* l : { &sizeLabel, &toneLabel, &widthLabel, &lowcutLabel })
        dim (*l, reverbUsed);

    for (auto& k : fxKnobs)
        if (k->id == "rvbmix")
        {
            dim (k->s, reverbUsed);
            dim (k->l, reverbUsed);
        }
    (void) thr;

    // CUTOFF funciona en todos los filtros (en Telephone es el centro y en los barridos el punto mas cerrado)

    dim (lengthBox, mode != 2 && (spaceOn || riser));
    dim (tremBox, riser);
    dim (dryToggle, riser);
}

void ReverseVerbAudioProcessorEditor::resized()
{
    const float scale = (float) getWidth() / (float) kW;
    canvas.setBounds (0, 0, kW, kH);
    canvas.setTransform (juce::AffineTransform::scale (scale));
    proc.setUiWidth (getWidth());
    sizeButton.setButtonText (juce::String ((int) std::round ((double) getWidth() * 100.0 / (double) kW)) + "%");
}

// ------------------------------------------------------------------
// Arrastrar audio dentro del plugin
// ------------------------------------------------------------------
void DropOverlay::paint (juce::Graphics& g)
{
    if (theme == nullptr)
        return;

    auto b = getLocalBounds().toFloat().reduced (2.0f);
    auto path = makePanelPath (b, theme->cut * 0.8f, theme->radius);

    g.setColour (theme->bgTop.withAlpha (0.82f));
    g.fillPath (path);

    juce::Path dashed;
    juce::PathStrokeType (2.0f).createDashedStroke (dashed, path, std::array<float, 2> { 10.0f, 7.0f }.data(), 2);
    g.setColour (theme->accent3);
    g.fillPath (dashed);

    g.setColour (theme->text);
    g.setFont (rvfont::make (20.0f, true).withExtraKerningFactor (0.15f));
    g.drawText (tr ("DROP AUDIO HERE"), b.withTrimmedBottom (18.0f), juce::Justification::centred);

    g.setColour (theme->textDim);
    g.setFont (rvfont::make (12.0f, false).withExtraKerningFactor (0.05f));
    g.drawText (tr ("any clip, one-shot or drum  (WAV, AIFF, FLAC, OGG, MP3)"),
                b.withTrimmedTop (36.0f), juce::Justification::centred);
}

static bool isAudioFileName (const juce::String& name)
{
    return name.endsWithIgnoreCase (".wav") || name.endsWithIgnoreCase (".aif") || name.endsWithIgnoreCase (".aiff")
        || name.endsWithIgnoreCase (".flac") || name.endsWithIgnoreCase (".ogg") || name.endsWithIgnoreCase (".mp3")
        || name.endsWithIgnoreCase (".wma") || name.endsWithIgnoreCase (".m4a");
}

bool ReverseVerbAudioProcessorEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (isAudioFileName (f))
            return true;

    return false;
}

void ReverseVerbAudioProcessorEditor::fileDragEnter (const juce::StringArray&, int, int)
{
    dropOverlay.setVisible (true);
    dropOverlay.toFront (false);
}

void ReverseVerbAudioProcessorEditor::fileDragExit (const juce::StringArray&)
{
    dropOverlay.setVisible (false);
}

// Flujo de 2 pasos: capturar/soltar el sonido -> el resultado suena solo una vez -> arrastrarlo al DAW.
void ReverseVerbAudioProcessorEditor::resultReady()
{
    dragZone.flash();

    // Escucha automatica (subida + original) solo si el DAW esta parado, para no encimar audio
    if (! proc.isHostPlaying() && ! proc.isPreviewing() && ! proc.isPlayingSource())
        proc.startPreview();

    statusMessage = dropHint (false);
}

// Donde soltar el archivo para que quede a tempo (el archivo ya empieza en un inicio de compas)
juce::String ReverseVerbAudioProcessorEditor::dropHint (bool shortForm) const
{
    const auto d = proc.getDropInfo();
    if (d.bpmChanged)                       // el DAW cambio de tempo despues de capturar
        return tr (shortForm ? "TEMPO CHANGED - CAPTURE AGAIN" : "The DAW tempo changed after the capture: capture again so it stays on tempo.");
    if (d.mode == 3)                        // sin posicion del DAW: se coloca por el inicio del archivo
    {
        if (d.beats < 0.5)
            return tr (shortForm ? "FILE START = WHERE YOUR SOUND STARTS" : "Ready! Put the start of the file right where your sound starts, with the grid on.");
        const double bars = d.beats / juce::jmax (1.0, d.beatsPerBar);
        const bool wholeBars = std::abs (bars - std::round (bars)) < 0.001;
        const juce::String amount = wholeBars
            ? tr (std::round (bars) == 1.0 ? "1 bar" : "%1 bars").replace ("%1", juce::String ((int) std::round (bars)))
            : tr (std::round (d.beats) == 1.0 ? "1 beat" : "%1 beats").replace ("%1", juce::String ((int) std::round (d.beats)));
        return tr (shortForm ? "FILE START %1 BEFORE YOUR SOUND" : "Ready! With the grid on, put the start of the file %1 before your sound: it lands on tempo by itself.")
                 .replace ("%1", shortForm ? amount.toUpperCase() : amount);
    }
    if (d.mode == 1 && d.bar < 1)          // el sonido esta al inicio de la cancion: no cabe antes del compas 1
        return tr (shortForm ? "STARTS BEFORE BAR 1" : "Ready! The riser starts before bar 1: move your sound a bar later to make room.");
    if (d.mode == 1)
        return tr (shortForm ? "DROP AT BAR %1" : "Ready! Drop it at bar %1 with the grid on: it lands on tempo by itself.")
                 .replace ("%1", juce::String (d.bar));
    if (d.mode == 2)
    {
        if (d.bar == 0)
            return tr (shortForm ? "DROP AT YOUR CLIP START" : "Ready! Drop it right where your clip starts: it lands on tempo by itself.");
        const juce::String n (std::abs (d.bar));
        if (d.bar < 0)
            return tr (shortForm ? "DROP %1 BAR(S) BEFORE YOUR CLIP" : "Ready! Drop it %1 bar(s) before your clip starts: it lands on tempo by itself.").replace ("%1", n);
        return tr (shortForm ? "DROP %1 BAR(S) AFTER YOUR CLIP START" : "Ready! Drop it %1 bar(s) after your clip starts: it lands on tempo by itself.").replace ("%1", n);
    }
    return shortForm ? juce::String() : tr ("Ready! Drag the result to your DAW, one bar before your sound.");
}

void ReverseVerbAudioProcessorEditor::filesDropped (const juce::StringArray& files, int, int)
{
    dropOverlay.setVisible (false);

    for (auto& path : files)
    {
        if (! isAudioFileName (path))
            continue;

        juce::File file (path);
        juce::String error;

        if (proc.loadAudioFile (file, error))
        {
            const bool ok = proc.renderNow();
            lastCapturedPeaksLen = -1;
            refreshWaveform();
            lastSignature = proc.getParamSignature();
            statusMessage = tr ("Loaded:") + " " + file.getFileName() + "  -  " + juce::String (proc.getCapturedSeconds(), 2) + " s";

            if (ok && ! proc.wasLastCaptureSilent())
                resultReady();
        }
        else
        {
            statusMessage = error;
        }

        return;
    }
}

void ReverseVerbAudioProcessorEditor::fillPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    const auto names = ReverseVerbAudioProcessor::getFactoryPresetNames();
    const auto cats  = ReverseVerbAudioProcessor::getFactoryPresetCategories();
    juce::String last;

    for (int i = 0; i < names.size(); ++i)
    {
        if (cats[i] != last)
        {
            last = cats[i];
            if (i > 0)
                presetBox.addSeparator();
            presetBox.addSectionHeading (tr (last));
        }
        presetBox.addItem (tr (names[i]), i + 1);
    }
}

// Animaciones: avanzan segun el tiempo REAL transcurrido, asi el movimiento se ve parejo aunque el sistema
// entregue los cuadros de forma irregular.
void ReverseVerbAudioProcessorEditor::runAnimations()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float dt = lastAnimMs > 0.0 ? juce::jlimit (0.001f, 0.1f, (float) ((now - lastAnimMs) / 1000.0)) : 0.016f;
    lastAnimMs = now;

    if (showFps)
    {
        ++fpsCount;
        if (fpsT0 == 0.0) fpsT0 = now;
        if (now - fpsT0 >= 1000.0) { fpsValue = (float) fpsCount * 1000.0f / (float) (now - fpsT0); fpsCount = 0; fpsT0 = now; }
    }

    // Vigilante de rendimiento: si la interfaz va lenta de forma sostenida, baja sola el nivel de animacion
    if (! isShowing() || animLevel == 0)
        lastTickMs = 0.0;
    else
    {
        const double nominalMs = 1000.0 / (animLevel >= 2 ? (animFps == 0 ? 60.0 : (double) animFps) : 30.0);

        if (lastTickMs > 0.0)
            dtEma = dtEma * 0.95 + juce::jmin (250.0, now - lastTickMs) * 0.05;

        lastTickMs = now;
        overload = (dtEma > nominalMs * 2.6) ? overload + 1 : juce::jmax (0, overload - 2);

        if (overload > 120)
        {
            overload = 0;
            dtEma = nominalMs;
            // no se guarda: es solo una proteccion temporal (infinito -> 60 -> 30 -> apagado)
            if (animFps == 0)       animFps = 60;
            else if (animFps >= 60) animFps = 30;
            else                    animLevel = 0;
            setAnimLevel (animLevel, false);
            return;
        }
    }

    ++animFrame;
    // la aparicion del resultado nunca debe quedarse a medias (aunque la animacion este apagada)
    waveform.tickReveal (dt);
    if (animLevel <= 0 || ! isShowing())
        return;

    accMotes += dt; accAmbient += dt; accKnobs += dt; accFx += dt;
    const bool full = animLevel >= 2;
    const float ivl = animFps == 0 ? 0.0f : 0.9f / (float) animFps;                   // intervalo entre cuadros de los efectos
    const bool ambientDue = full && accAmbient >= ivl;
    const bool knobsDue   = full && accKnobs >= ivl * 1.5f;
    const bool fxDue      = full && accFx >= ivl * 1.4f;
    const bool motesDue   = accMotes >= (full ? ivl : 0.066f);

    tickAnimations (dt, knobsDue, ambientDue);

    const float lvl = juce::jmax (proc.getInLevel(), proc.getOutLevel());

    if (full)
    {
        if (ambientDue)
        {
            accAmbient = 0.0f;
            const auto nr = ambientRect();
            canvas.repaint (nr.getUnion (lastAmbientRect).expanded (3));
            lastAmbientRect = nr;
            canvas.repaint (logoRect());                       // el logo se mueve en cada theme
        }

        if (knobsDue) accKnobs = 0.0f;

        if (fxDue)
        {
            accFx = 0.0f;
            if (proc.hasResult())
            {
                waveform.animLevel = animLevel;
                waveform.animTime = lookAndFeel.animTime;
                waveFx.repaint();
            }
        }

        const float target = lvl > 0.01f ? juce::jlimit (0.0f, 1.0f, lvl * 1.4f) : 0.0f;
        const float kg = 1.0f - std::pow (1.0f - (target > logoGlow ? 0.5f : 0.12f), juce::jlimit (0.2f, 6.0f, dt * 30.0f));
        const float ng = logoGlow + (target - logoGlow) * kg;

        if (std::abs (ng - logoGlow) > 0.015f || (ng < 0.02f && logoGlow != 0.0f))
        {
            logoGlow = ng < 0.02f ? 0.0f : ng;
            canvas.repaint (logoRect());
        }
    }

    if (motesDue)
    {
        tickMotes (lvl, accMotes);
        accMotes = 0.0f;
    }
}

void ReverseVerbAudioProcessorEditor::timerCallback()
{
    // Si la sincronia de pantalla no llega (algunos hosts / ventanas en segundo plano),
    // el temporizador mueve las animaciones para que nada se quede congelado.
    if (vblank == nullptr || juce::Time::getMillisecondCounterHiRes() - lastAnimMs > 250.0)
        runAnimations();

    // En Total el temporizador sigue los FPS elegidos; con 60 la logica del plugin corre a la mitad (30 Hz)
    if (animLevel >= 2 && animFps == 60 && ((++fastPhase) & 1) != 0)
        return;
    const bool capturing  = proc.isCapturing();
    const bool armedNow   = proc.isArmed();
    const bool previewing = proc.isPreviewing();
    const bool playingSrc = proc.isPlayingSource();

    captureButton.setButtonText (capturing ? tr ("STOP") : (armedNow ? tr ("WAITING...") : tr ("CAPTURE")));
    previewButton.setButtonText (previewing ? tr ("STOP") : tr ("PREVIEW"));
    playButton.setButtonText    (playingSrc ? tr ("STOP") : tr ("PLAY"));

    captureButton.setToggleState (capturing || armedNow,  juce::dontSendNotification);
    previewButton.setToggleState (previewing, juce::dontSendNotification);
    playButton.setToggleState    (playingSrc, juce::dontSendNotification);

    const int srcIdx = sourceBox.getSelectedItemIndex();
    vocalPill.setToggleState (srcIdx == 0, juce::dontSendNotification);
    instrPill.setToggleState (srcIdx == 1, juce::dontSendNotification);

    {
        const int mode = (int) proc.apvts.getRawParameterValue ("mode")->load();
        for (int i = 0; i < 3; ++i)
            modePills[i].setToggleState (i == mode, juce::dontSendNotification);

        auto pv = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };

        int mask = 0;
        if (mode != 2 && pv ("spaceon") > 0.5f) mask |= 1;
        if (mode == 0 && pv ("spaceon") > 0.5f) mask |= 2;
        if (pv ("harmon") > 0.5f && (std::abs (pv ("pitch")) > 0.01f || std::abs (pv ("formant")) > 0.01f || pv ("harm") > 0.5f)) mask |= 4;
        if (pv ("distn") > 0.5f && pv ("disttype") > 0.5f) mask |= 8;
        if (pv ("modn")  > 0.5f && pv ("modtype")  > 0.5f) mask |= 16;
        if (pv ("filtn") > 0.5f && pv ("ftype")    > 0.5f) mask |= 32;
        if (pv ("timen") > 0.5f && pv ("timefx")   > 0.5f) mask |= 64;
        if (pv ("deln")  > 0.5f && pv ("deltype")  > 0.5f) mask |= 128;

        if (mask != tabActiveMask)
        {
            tabActiveMask = mask;
            static const char* names[8] = { "SPACE", "RISER", "PITCH", "DIST", "MOD", "FILTER", "TIME", "DELAY" };
            for (int i = 0; i < 8; ++i)
                tabButtons[i].setButtonText (tr (names[i]) + ((mask & (1 << i)) ? juce::String::fromUTF8 (" \xe2\x80\xa2") : juce::String()));
        }

        waveform.setMode (mode);
        waveform.setExportsOriginal (proc.apvts.getRawParameterValue ("dry")->load() > 0.5f);

        if (mode != lastMode)
        {
            lastMode = mode;
            updateModeDimming();
            canvas.repaint();
        }
    }

    bpmSlider.setAlpha (bpmAutoToggle.getToggleState() ? 0.45f : 1.0f);
    dragZone.setReady (proc.hasResult());

    if (capturing)
        captureButton.repaint();

    if (proc.hasResult() && (++animTick % 2) == 0)
        dragZone.repaint();

    inMeter.setLevel  (proc.getInLevel());
    outMeter.setLevel (proc.getOutLevel());

    // Estado
    juce::String text;

    if (statusMessage.isNotEmpty())
        text = statusMessage;
    else if (armedNow)
        text = tr ("Armed: press PLAY in your DAW (it starts recording by itself)");
    else if (capturing && proc.getCapturedSeconds() > 1.5 && proc.getCapturePeak() < 0.002f)
        text = tr ("Recording, but NO sound reaches the plugin. Send your audio to this mixer track.");
    else if (capturing)
        text = tr ("Recording... ") + juce::String (proc.getCapturedSeconds(), 1) + " s " + tr ("(play audio in your DAW)");
    else if (proc.hasCapture())
        text = tr ("Captured:") + " " + juce::String (proc.getCapturedSeconds(), 1) + " s";
    else
        text = {};                                   // sin mensaje: el tutorial ya lo explica

    if (showFps) fpsButton.setButtonText (juce::String (fpsValue, 0) + " FPS");
    statusLabel.setText (text, juce::dontSendNotification);

    // Duracion del resultado y tempo en uso
    if (proc.hasResult())
    {
        const auto hint = dropHint (true);
        timeLabel.setText (juce::String (proc.getResultSeconds(), 2) + " S   |   "
                           + juce::String ((int) std::round (proc.getEffectiveBpm())) + " BPM"
                           + (hint.isNotEmpty() ? "   |   " + hint : juce::String()),
                           juce::dontSendNotification);
    }
    else
        timeLabel.setText ({}, juce::dontSendNotification);

    // Vista de captura (se actualiza mientras graba y al cambiar la longitud)
    {
        const int len = (int) (proc.getCapturedSeconds() * 1000.0);
        if (len != lastCapturedPeaksLen)
        {
            lastCapturedPeaksLen = len;
            std::vector<float> cp;
            proc.getCapturedPeaks (cp, 300);
            captureView.setPeaks (cp);
        }

        captureView.setRecording (capturing);
        captureView.setSelection (proc.getSelectionStart(), proc.getSelectionEnd());
        captureView.setPlayhead (playingSrc ? proc.getSourceFraction() : -1.0f);
    }

    // Forma de onda
    waveform.setCaptureState (capturing ? 2 : (armedNow ? 1 : 0), (float) proc.getCapturedSeconds(), proc.getInLevel() * 4.0f);
    if (capturing || armedNow)
    {
        waveform.clearData ("Recording...");
    }
    else
    {
        // Captura recien terminada: calcular y mostrar el resultado
        if (wasCapturing && proc.hasCapture())
        {
            const bool ok = proc.renderNow();
            refreshWaveform();
            lastSignature = proc.getParamSignature();   // ya calculado: no repetir el render

            if (proc.wasLastCaptureSilent())
                statusMessage = tr ("The capture is silent: no sound reached the plugin. Route your audio to this mixer track.");
            else if (ok)
                resultReady();
        }

        // Cambio de parametros: recalcular cuando se dejan de mover
        if (proc.hasCapture())
        {
            auto signature = proc.getParamSignature();

            if (signature != lastSignature)
            {
                lastSignature = signature;
                paramsDirty = true;
                settleTicks = 6;
            }
            else if (paramsDirty && --settleTicks <= 0)
            {
                paramsDirty = false;
                proc.renderNow();
                refreshWaveform();
            }
        }
    }

    wasCapturing = capturing;

    waveform.setPlayhead (previewing ? proc.getPreviewFraction() : -1.0f);
}
