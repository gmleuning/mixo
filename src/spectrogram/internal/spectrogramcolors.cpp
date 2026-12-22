/*
 * Audacity: A Digital Audio Editor
 */
#include "internal/spectrogramcolors.h"

#include <array>
#include <optional>

#include "internal/roseuscolormaps.h"

#include "ui/themecolor.h"

namespace au::spectrogram {
unsigned char SpectrogramColors::gradient_pre[ColorGradientTotal][colorSchemes][gradientSteps][3];

// The stops of the theme's gradient, unselected and selected
static constexpr int THEME_GRADIENT_STEPS = 4;
using ThemeStops = std::array<std::array<QColor, THEME_GRADIENT_STEPS + 1>, 2>;

static ThemeStops themeStops()
{
    ThemeStops stops;
    for (int i = 0; i <= THEME_GRADIENT_STEPS; ++i) {
        stops[0][i] = muse::ui::themeColor(QString("spectrogram_color_%1").arg(i + 1), Qt::black);
        stops[1][i] = muse::ui::themeColor(QString("spectrogram_selected_color_%1").arg(i + 1), Qt::black);
    }
    return stops;
}

void SpectrogramColors::PreComputeGradient()
{
    static std::optional<ThemeStops> computedFor;
    const ThemeStops stops = themeStops();
    if (computedFor == stops) {
        return;
    }
    computedFor = stops;

    // Keep in correspondence with enum Au3SpectrogramSettings::ColorScheme

    // colorScheme 0: Color (New)
    std::copy_n(&roseusColormap[0][0], gradientSteps * 3, &gradient_pre[ColorGradientUnselected][0][0][0]);
    std::copy_n(&roseusSelectedColormap[0][0], gradientSteps * 3, &gradient_pre[ColorGradientTimeSelected][0][0][0]);
    std::copy_n(&roseusFrequencySelectedColormap[0][0], gradientSteps * 3, &gradient_pre[ColorGradientTimeAndFrequencySelected][0][0][0]);
    std::fill_n(&gradient_pre[ColorGradientEdge][0][0][0], gradientSteps * 3, 0);

    for (int selected = 0; selected < ColorGradientTotal; selected++) {
        // The gradient of the current theme
        const int gsteps = THEME_GRADIENT_STEPS;
        float gradient[gsteps + 1][3];
        for (int j = 0; j < (gsteps + 1); j++) {
            const QColor& c = stops[selected == ColorGradientUnselected ? 0 : 1][j];
            gradient[ j] [0] = c.red() / 255.0;
            gradient[ j] [1] = c.green() / 255.0;
            gradient[ j] [2] = c.blue() / 255.0;
        }

        // colorScheme 1: Color (from theme)
        for (int i = 0; i < gradientSteps; i++) {
            float r, g, b;
            float value = float(i) / gradientSteps;

            int left = (int)(value * gsteps);
            int right = (left == gsteps ? gsteps : left + 1);

            float rweight = (value * gsteps) - left;
            float lweight = 1.0 - rweight;

            r = (gradient[left][0] * lweight) + (gradient[right][0] * rweight);
            g = (gradient[left][1] * lweight) + (gradient[right][1] * rweight);
            b = (gradient[left][2] * lweight) + (gradient[right][2] * rweight);

            switch (selected) {
            case ColorGradientUnselected:
                // not dimmed
                break;

            case ColorGradientTimeAndFrequencySelected:
                // the selected gradient as it is
                break;

            case ColorGradientTimeSelected:
                // partly dimmed
                r *= 0.75f;
                g *= 0.75f;
                b *= 0.75f;
                break;

            // For now edge colour is just black (or white if grey-scale)
            // Later we might invert or something else funky.
            case ColorGradientEdge:
                // fully dimmed
                r = 0;
                g = 0;
                b = 0;
                break;
            }
            gradient_pre[selected][1][i][0] = (unsigned char)(255 * r);
            gradient_pre[selected][1][i][1] = (unsigned char)(255 * g);
            gradient_pre[selected][1][i][2] = (unsigned char)(255 * b);
        }

        // colorScheme 3: Inverse Grayscale
        for (int i = 0; i < gradientSteps; i++) {
            float r, g, b;
            float value = float(i) / gradientSteps;

            r = g = b = value;

            switch (selected) {
            case ColorGradientUnselected:
                // not dimmed
                break;

            case ColorGradientTimeAndFrequencySelected:
            // else fall through to SAME grayscale colour as normal selection.
            // The white lines show it up clearly enough.

            case ColorGradientTimeSelected:
                // partly dimmed
                r = r * 0.75f + 0.25f;
                g = g * 0.75f + 0.25f;
                b = b * 0.75f + 0.25f;
                break;

            case ColorGradientEdge:
                r = 1.0f;
                g = 1.0f;
                b = 1.0f;
                break;
            }
            gradient_pre[selected][3][i][0] = (unsigned char)(255 * r);
            gradient_pre[selected][3][i][1] = (unsigned char)(255 * g);
            gradient_pre[selected][3][i][2] = (unsigned char)(255 * b);
        }

        // colorScheme 2: Grayscale (=Old grayscale)
        for (int i = 0; i < gradientSteps; i++) {
            float r, g, b;
            float value = float(i) / gradientSteps;

            r = g = b = 0.84 - 0.84 * value;

            switch (selected) {
            case ColorGradientUnselected:
                // not dimmed
                break;

            case ColorGradientTimeAndFrequencySelected:
            // else fall through to SAME grayscale colour as normal selection.
            // The white lines show it up clearly enough.

            case ColorGradientTimeSelected:
                // partly dimmed
                r *= 0.75f;
                g *= 0.75f;
                b *= 0.75f;
                break;

            // For now edge colour is just black (or white if grey-scale)
            // Later we might invert or something else funky.
            case ColorGradientEdge:
                // fully dimmed
                r = 1.0f;
                g = 1.0f;
                b = 1.0f;
                break;
            }
            gradient_pre[selected][2][i][0] = (unsigned char)(255 * r);
            gradient_pre[selected][2][i][1] = (unsigned char)(255 * g);
            gradient_pre[selected][2][i][2] = (unsigned char)(255 * b);
        }
    }
}
}
