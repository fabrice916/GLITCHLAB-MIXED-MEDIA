
#include <cstring>
#include <cstdint>

#include "ofxImageEffect.h"

// ============================================================
// GLITCHLAB MIXED MEDIA - OpenFX Foundation
// Initial version: RGBA 8-bit passthrough
// ============================================================

static OfxHost* gHost = nullptr;
static OfxPropertySuiteV1* gPropertySuite = nullptr;
static OfxImageEffectSuiteV1* gEffectSuite = nullptr;

// ------------------------------------------------------------
// Load OpenFX host suites
// ------------------------------------------------------------

static OfxStatus loadPlugin()
{
    if (!gHost || !gHost->fetchSuite)
        return kOfxStatErrMissingHostFeature;

    gPropertySuite =
        const_cast<OfxPropertySuiteV1*>(
            static_cast<const OfxPropertySuiteV1*>(
                gHost->fetchSuite(
                    gHost->host,
                    kOfxPropertySuite,
                    1
                )
            )
        );

    gEffectSuite =
        const_cast<OfxImageEffectSuiteV1*>(
            static_cast<const OfxImageEffectSuiteV1*>(
                gHost->fetchSuite(
                    gHost->host,
                    kOfxImageEffectSuite,
                    1
                )
            )
        );

    if (!gPropertySuite || !gEffectSuite)
        return kOfxStatErrMissingHostFeature;

    return kOfxStatOK;
}

// ------------------------------------------------------------
// Describe plugin
// ------------------------------------------------------------

static OfxStatus describe(OfxImageEffectHandle effect)
{
    OfxPropertySetHandle props = nullptr;

    OfxStatus status =
        gEffectSuite->getPropertySet(effect, &props);

    if (status != kOfxStatOK)
        return status;

    gPropertySuite->propSetString(
        props, kOfxPropLabel, 0,
        "GLITCHLAB MIXED MEDIA"
    );

    gPropertySuite->propSetString(
        props,
        kOfxImageEffectPropSupportedContexts,
        0,
        kOfxImageEffectContextFilter
    );

    gPropertySuite->propSetString(
        props,
        kOfxImageEffectPropSupportedPixelDepths,
        0,
        kOfxBitDepthByte
    );

    gPropertySuite->propSetInt(
        props,
        kOfxImageEffectPropSupportsTiles,
        0,
        0
    );

    gPropertySuite->propSetInt(
        props,
        kOfxImageEffectPropSupportsMultiResolution,
        0,
        0
    );

    gPropertySuite->propSetInt(
        props,
        kOfxImageEffectPropTemporalClipAccess,
        0,
        0
    );

    return kOfxStatOK;
}

// ------------------------------------------------------------
// Describe filter input
// ------------------------------------------------------------

static OfxStatus describeInContext(
    OfxImageEffectHandle effect
)
{
    OfxPropertySetHandle clipProps = nullptr;

    OfxStatus status = gEffectSuite->clipDefine(
        effect,
        kOfxImageEffectSimpleSourceClipName,
        &clipProps
    );

    if (status != kOfxStatOK)
        return status;

    gPropertySuite->propSetString(
        clipProps,
        kOfxImageEffectPropSupportedComponents,
        0,
        kOfxImageComponentRGBA
    );

    return kOfxStatOK;
}

// ------------------------------------------------------------
// Render passthrough image
// ------------------------------------------------------------

static OfxStatus render(
    OfxImageEffectHandle effect,
    OfxPropertySetHandle inArgs
)
{
    if (!gEffectSuite || !gPropertySuite)
        return kOfxStatErrMissingHostFeature;

    OfxTime time = 0.0;

    gPropertySuite->propGetDouble(
        inArgs,
        kOfxPropTime,
        0,
        &time
    );

    OfxImageClipHandle sourceClip = nullptr;
    OfxImageClipHandle outputClip = nullptr;

    OfxStatus status = gEffectSuite->clipGetHandle(
        effect,
        kOfxImageEffectSimpleSourceClipName,
        &sourceClip,
        nullptr
    );

    if (status != kOfxStatOK)
        return status;

    status = gEffectSuite->clipGetHandle(
        effect,
        kOfxImageEffectOutputClipName,
        &outputClip,
        nullptr
    );

    if (status != kOfxStatOK)
        return status;

    OfxPropertySetHandle sourceImage = nullptr;
    OfxPropertySetHandle outputImage = nullptr;

    status = gEffectSuite->clipGetImage(
        sourceClip,
        time,
        nullptr,
        &sourceImage
    );

    if (status != kOfxStatOK || !sourceImage)
        return kOfxStatFailed;

    status = gEffectSuite->clipGetImage(
        outputClip,
        time,
        nullptr,
        &outputImage
    );

    if (status != kOfxStatOK || !outputImage)
    {
        gEffectSuite->clipReleaseImage(sourceImage);
        return kOfxStatFailed;
    }

    void* sourceData = nullptr;
    void* outputData = nullptr;

    int sourceBounds[4] = { 0, 0, 0, 0 };
    int outputBounds[4] = { 0, 0, 0, 0 };

    int sourceRowBytes = 0;
    int outputRowBytes = 0;

    gPropertySuite->propGetPointer(
        sourceImage,
        kOfxImagePropData,
        0,
        &sourceData
    );

    gPropertySuite->propGetPointer(
        outputImage,
        kOfxImagePropData,
        0,
        &outputData
    );

    for (int i = 0; i < 4; ++i)
    {
        gPropertySuite->propGetInt(
            sourceImage,
            kOfxImagePropBounds,
            i,
            &sourceBounds[i]
        );

        gPropertySuite->propGetInt(
            outputImage,
            kOfxImagePropBounds,
            i,
            &outputBounds[i]
        );
    }

    gPropertySuite->propGetInt(
        sourceImage,
        kOfxImagePropRowBytes,
        0,
        &sourceRowBytes
    );

    gPropertySuite->propGetInt(
        outputImage,
        kOfxImagePropRowBytes,
        0,
        &outputRowBytes
    );

    if (!sourceData || !outputData)
    {
        gEffectSuite->clipReleaseImage(sourceImage);
        gEffectSuite->clipReleaseImage(outputImage);
        return kOfxStatFailed;
    }

    int x1 = sourceBounds[0] > outputBounds[0]
        ? sourceBounds[0] : outputBounds[0];

    int y1 = sourceBounds[1] > outputBounds[1]
        ? sourceBounds[1] : outputBounds[1];

    int x2 = sourceBounds[2] < outputBounds[2]
        ? sourceBounds[2] : outputBounds[2];

    int y2 = sourceBounds[3] < outputBounds[3]
        ? sourceBounds[3] : outputBounds[3];

    const int bytesPerPixel = 4;

    if (x2 > x1 && y2 > y1)
    {
        const std::size_t copyBytes =
            static_cast<std::size_t>(
                (x2 - x1) * bytesPerPixel
            );

        for (int y = y1; y < y2; ++y)
        {
            const auto* src =
                static_cast<const std::uint8_t*>(sourceData)
                + (y - sourceBounds[1]) * sourceRowBytes
                + (x1 - sourceBounds[0]) * bytesPerPixel;

            auto* dst =
                static_cast<std::uint8_t*>(outputData)
                + (y - outputBounds[1]) * outputRowBytes
                + (x1 - outputBounds[0]) * bytesPerPixel;

            std::memcpy(dst, src, copyBytes);
        }
    }

    gEffectSuite->clipReleaseImage(sourceImage);
    gEffectSuite->clipReleaseImage(outputImage);

    return kOfxStatOK;
}

// ------------------------------------------------------------
// Main plugin action dispatcher
// ------------------------------------------------------------

static OfxStatus mainEntry(
    const char* action,
    const void* handle,
    OfxPropertySetHandle inArgs,
    OfxPropertySetHandle outArgs
)
{
    (void)outArgs;

    if (!action)
        return kOfxStatErrValue;

    OfxImageEffectHandle effect =
        static_cast<OfxImageEffectHandle>(
            const_cast<void*>(handle)
        );

    if (std::strcmp(action, kOfxActionLoad) == 0)
        return loadPlugin();

    if (std::strcmp(action, kOfxActionUnload) == 0)
        return kOfxStatOK;

    if (std::strcmp(action, kOfxActionDescribe) == 0)
        return describe(effect);

    if (std::strcmp(
        action,
        kOfxImageEffectActionDescribeInContext
    ) == 0)
        return describeInContext(effect);

    if (std::strcmp(
        action,
        kOfxImageEffectActionRender
    ) == 0)
        return render(effect, inArgs);

    return kOfxStatReplyDefault;
}

// ------------------------------------------------------------
// Host registration
// ------------------------------------------------------------

static void setHost(OfxHost* host)
{
    gHost = host;
}

// ------------------------------------------------------------
// Plugin registration
// ------------------------------------------------------------

static OfxPlugin plugin =
{
    kOfxImageEffectPluginApi,
    1,
    "com.glitchlab.mixedmedia",
    1,
    0,
    setHost,
    mainEntry
};

// ------------------------------------------------------------
// Required OpenFX exports
// ------------------------------------------------------------

OfxExport int OfxGetNumberOfPlugins(void)
{
    return 1;
}

OfxExport OfxPlugin* OfxGetPlugin(int index)
{
    if (index == 0)
        return &plugin;

    return nullptr;
}
