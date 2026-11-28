#include "CCBGlyphs.h"
#include <cmath>

namespace ccb::glyphs
{

namespace
{
    constexpr float pi = juce::MathConstants<float>::pi;

    void stroke (juce::Graphics& g, const juce::Path& p, juce::Colour c, float w = 1.5f)
    {
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    /** Courbe y = f(x) sur x in [-1, 1], dessinee dans r. */
    template <typename F>
    juce::Path curve (juce::Rectangle<float> r, F f, int n = 32)
    {
        juce::Path p;
        for (int i = 0; i <= n; ++i)
        {
            const float x = -1.0f + 2.0f * (float) i / (float) n;
            const float y = juce::jlimit (-1.0f, 1.0f, f (x));
            const juce::Point<float> pt (r.getX() + (x + 1.0f) * 0.5f * r.getWidth(), r.getCentreY() - y * r.getHeight() * 0.5f);
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        return p;
    }

    juce::Rectangle<float> square (juce::Rectangle<float> r)
    {
        const float s = juce::jmin (r.getWidth(), r.getHeight());
        return r.withSizeKeepingCentre (s, s);
    }
}

IconPainter tapeSpeed (int chevrons)
{
    return [chevrons] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
    {
        const auto s = square (r);
        const float rad = s.getHeight() * 0.36f;
        const juce::Point<float> ctr (r.getX() + rad, r.getCentreY());
        juce::Path reel;
        reel.addEllipse (juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (ctr));
        stroke (g, reel, c, 1.3f);
        g.setColour (c);
        g.fillEllipse (juce::Rectangle<float> (rad * 0.5f, rad * 0.5f).withCentre (ctr));
        for (int k = 0; k < 3; ++k)
        {
            juce::Path sp;
            const float a = (float) k * 2.0f * pi / 3.0f;
            sp.startNewSubPath (ctr.getPointOnCircumference (rad * 0.3f, a));
            sp.lineTo (ctr.getPointOnCircumference (rad * 0.85f, a));
            stroke (g, sp, c, 1.0f);
        }
        // Chevrons de vitesse
        const float x0 = ctr.x + rad + 3.0f;
        const float step = juce::jmin (rad * 0.55f, (r.getRight() - x0 - rad * 0.4f) / 3.0f);
        const float ch = rad * 0.6f;
        for (int k = 0; k < chevrons; ++k)
        {
            juce::Path v;
            const float x = x0 + (float) k * step;
            v.startNewSubPath (x, r.getCentreY() - ch);
            v.lineTo (x + ch * 0.55f, r.getCentreY());
            v.lineTo (x, r.getCentreY() + ch);
            stroke (g, v, c, 1.4f);
        }
    };
}

IconPainter distortionMode (int mode)
{
    return [mode] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
    {
        g.setColour (c.withAlpha (0.25f));
        g.drawLine (r.getX(), r.getCentreY(), r.getRight(), r.getCentreY(), 0.8f);
        juce::Path p;
        switch (mode)
        {
            case 0: p = curve (r, [] (float x) { return std::tanh (2.2f * x) * 0.95f; }); break;
            case 1: p = curve (r, [] (float x) { return x > 0 ? std::tanh (2.8f * x) * 0.95f : std::tanh (1.4f * x) * 0.7f; }); break;
            case 2: p = curve (r, [] (float x) { return juce::jlimit (-0.75f, 0.75f, 2.6f * x); }); break;
            case 3: p = curve (r, [] (float x) { return std::tanh (9.0f * x) * 0.9f; }); break;
            default: p = curve (r, [] (float x) { return 0.9f * std::sin (2.6f * pi * x * 0.5f); }); break;
        }
        stroke (g, p, c, 1.6f);
    };
}

IconPainter compOpto()
{
    return [] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
    {
        // Ampoule (EL) qui eclaire une cellule
        const auto s = square (r);
        const float rad = s.getHeight() * 0.3f;
        const juce::Point<float> bulb (r.getX() + rad + 2.0f, r.getCentreY() - 2.0f);
        juce::Path b;
        b.addEllipse (juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (bulb));
        stroke (g, b, c, 1.3f);
        g.setColour (c);
        g.fillRect (bulb.x - rad * 0.5f, bulb.y + rad + 1.0f, rad, 3.0f);
        for (int k = -1; k <= 1; ++k)
        {
            juce::Path ray;
            ray.startNewSubPath (bulb.x + rad + 2.0f, bulb.y + (float) k * rad * 0.6f);
            ray.lineTo (bulb.x + rad + 7.0f, bulb.y + (float) k * rad * 0.9f);
            stroke (g, ray, c.withAlpha (0.7f), 1.0f);
        }
        g.drawRoundedRectangle (juce::Rectangle<float> (r.getRight() - rad * 1.4f, r.getCentreY() - rad * 1.1f, rad * 1.3f, rad * 2.2f), 2.0f, 1.3f);
    };
}

IconPainter compVca()
{
    return [] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
    {
        // Triangle d'amplificateur + fleche de commande
        const auto s = r.withSizeKeepingCentre (r.getHeight() * 1.3f, r.getHeight());
        juce::Path t;
        t.startNewSubPath (s.getX(), s.getY());
        t.lineTo (s.getRight(), s.getCentreY());
        t.lineTo (s.getX(), s.getBottom());
        t.closeSubPath();
        stroke (g, t, c, 1.4f);
        juce::Path a;
        a.startNewSubPath (s.getCentreX(), s.getY() - 1.0f);
        a.lineTo (s.getCentreX(), s.getCentreY() - s.getHeight() * 0.18f);
        stroke (g, a, c, 1.4f);
    };
}

IconPainter compFet()
{
    return [] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
    {
        // Symbole de transistor a effet de champ
        const auto s = square (r);
        const float x = s.getCentreX();
        juce::Path p;
        p.startNewSubPath (s.getX(), s.getCentreY());
        p.lineTo (x - 3.0f, s.getCentreY());
        p.startNewSubPath (x - 3.0f, s.getY() + 2.0f);
        p.lineTo (x - 3.0f, s.getBottom() - 2.0f);
        p.startNewSubPath (x + 1.0f, s.getY() + 2.0f);
        p.lineTo (x + 1.0f, s.getBottom() - 2.0f);
        p.startNewSubPath (x + 1.0f, s.getY() + 5.0f);
        p.lineTo (s.getRight(), s.getY() + 5.0f);
        p.lineTo (s.getRight(), s.getY());
        p.startNewSubPath (x + 1.0f, s.getBottom() - 5.0f);
        p.lineTo (s.getRight(), s.getBottom() - 5.0f);
        p.lineTo (s.getRight(), s.getBottom());
        stroke (g, p, c, 1.3f);
    };
}

IconPainter allButtons()
{
    return [] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
    {
        const auto s = square (r).reduced (1.0f);
        const float w = s.getWidth() / 2.0f;
        for (int i = 0; i < 4; ++i)
        {
            auto b = juce::Rectangle<float> (s.getX() + (float) (i % 2) * w, s.getY() + (float) (i / 2) * w, w, w).reduced (2.0f);
            g.setColour (c);
            g.fillRoundedRectangle (b, 1.5f);
        }
    };
}

IconPainter noiseType (int type)
{
    return [type] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
    {
        const auto s = square (r);
        switch (type)
        {
            case 0: // Vinyl : disque + sillons
            {
                const float rad = s.getHeight() * 0.48f;
                juce::Path d;
                d.addEllipse (juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (s.getCentre()));
                stroke (g, d, c, 1.3f);
                g.setColour (c.withAlpha (0.6f));
                g.drawEllipse (juce::Rectangle<float> (rad * 1.3f, rad * 1.3f).withCentre (s.getCentre()), 0.8f);
                g.setColour (c);
                g.fillEllipse (juce::Rectangle<float> (rad * 0.5f, rad * 0.5f).withCentre (s.getCentre()));
                break;
            }
            case 1: // Tape Hiss : deux bobines
            case 2: // Cassette : boitier + deux bobines
            {
                if (type == 2)
                {
                    g.setColour (c);
                    g.drawRoundedRectangle (r.withSizeKeepingCentre (r.getWidth(), r.getHeight() * 0.8f), 2.0f, 1.2f);
                }
                const float rad = r.getHeight() * (type == 2 ? 0.2f : 0.3f);
                for (float fx : { 0.3f, 0.7f })
                {
                    juce::Path e;
                    e.addEllipse (juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre ({ r.getX() + r.getWidth() * fx, r.getCentreY() }));
                    stroke (g, e, c, 1.2f);
                }
                break;
            }
            case 3: // Hum : onde avec harmoniques
                stroke (g, curve (r, [] (float x) { return 0.8f * std::sin (2.0f * pi * x) + 0.2f * std::sin (6.0f * pi * x); }), c, 1.4f);
                break;
            case 4: // Radio : cadran + aiguille
            {
                g.setColour (c);
                g.drawRoundedRectangle (r.withSizeKeepingCentre (r.getWidth(), r.getHeight() * 0.7f), 2.0f, 1.2f);
                for (int k = 0; k < 6; ++k)
                    g.fillRect (r.getX() + 3.0f + (float) k * (r.getWidth() - 6.0f) / 5.0f, r.getCentreY() - r.getHeight() * 0.3f, 1.0f, 3.0f);
                g.setColour (colours::magenta.withAlpha (c.getFloatAlpha()));
                g.fillRect (r.getX() + r.getWidth() * 0.6f, r.getCentreY() - r.getHeight() * 0.33f, 1.5f, r.getHeight() * 0.66f);
                break;
            }
            case 5: // Digital : pixels
            {
                const float cell = r.getHeight() / 3.0f;
                const int pattern[] = { 1, 0, 1, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 1 };
                for (int k = 0; k < 15; ++k)
                    if (pattern[k])
                    {
                        g.setColour (c);
                        g.fillRect (r.getX() + (float) (k % 5) * r.getWidth() / 5.0f + 1.0f, r.getY() + (float) (k / 5) * cell + 1.0f,
                                    r.getWidth() / 5.0f - 2.0f, cell - 2.0f);
                    }
                break;
            }
            default: // White / Pink / Brown : trace plus ou moins lisse
            {
                const float smooth = type == 6 ? 0.0f : (type == 7 ? 0.55f : 0.85f);
                juce::Random rnd (17 + type);
                float v = 0.0f;
                juce::Path p;
                for (int i = 0; i <= 20; ++i)
                {
                    v = v * smooth + (rnd.nextFloat() * 2.0f - 1.0f) * (1.0f - smooth * 0.7f);
                    const juce::Point<float> pt (r.getX() + r.getWidth() * (float) i / 20.0f,
                                                 r.getCentreY() - juce::jlimit (-1.0f, 1.0f, v) * r.getHeight() * 0.45f);
                    if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
                }
                stroke (g, p, c, 1.2f);
                break;
            }
        }
    };
}

IconPainter snowflake()
{
    return [] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
    {
        const auto s = square (r);
        const auto ctr = s.getCentre();
        const float rad = s.getHeight() * 0.48f;
        juce::Path p;
        for (int k = 0; k < 6; ++k)
        {
            const float a = (float) k * pi / 3.0f;
            const auto tip = ctr.getPointOnCircumference (rad, a);
            p.startNewSubPath (ctr);
            p.lineTo (tip);
            const auto mid = ctr.getPointOnCircumference (rad * 0.6f, a);
            p.startNewSubPath (mid);
            p.lineTo (mid.getPointOnCircumference (rad * 0.3f, a - 0.6f));
            p.startNewSubPath (mid);
            p.lineTo (mid.getPointOnCircumference (rad * 0.3f, a + 0.6f));
        }
        stroke (g, p, c, 1.3f);
    };
}

} // namespace ccb::glyphs
