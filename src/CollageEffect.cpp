
#include <algorithm>
#include <cstring>
#include <cstdint>

#include "ofxImageEffect.h"

static OfxHost* gHost = nullptr;
static OfxPropertySuiteV1* gPropertySuite = nullptr;
static OfxImageEffectSuiteV1* gEffectSuite = nullptr;

static OfxStatus loadPlugin()
{
    if (!gHost || !gHost->fetchSuite)
        return kOfxStatErrMissingHostFeature;

   gProp = const_cast<OfxPropertySuiteV1*>(static_cast<const OfxPropertySuiteV1*>(host->fetchSuite(host->host, kOfxPropertySuite, 1)));

    gEffect = const_cast<OfxImageEffectSuiteV1*>(static_cast<const OfxImageEffectSuiteV1*>(host->fetchSuite(host->host, kOfxImageEffectSuite, 1)));
gPropertySuite = const_cast<OfxPropertySuiteV1*>(
    static_cast<const OfxPropertySuiteV1*>(
        gHost->fetchSuite(gHost->host, kOfxPropertySuite, 1)));

gEffectSuite = const_cast<OfxImageEffectSuiteV1*>(
    static_cast<const OfxImageEffectSuiteV1*>(
        gHost->fetchSuite(gHost->host, kOfxImageEffectSuite, 1)));
    if (!gPropertySuite || !gEffectSuite)
        return kOfxStatErrMissingHostFeature;

    return kOfxStatOK;
}

static OfxStatus describe(OfxImageEffectHandle effect)
{
    OfxPropertySetHandle props = nullptr;

    if (gEffectSuite->getPropertySet(effect, &props) != kOfxStatOK)
        return kOfxStatFailed;

    gPropertySuite->propSetString(
        props, kOfxPropLabel, 0, "GLITCHLAB MIXED MEDIA");

    gPropertySuite->propSetString(
        props, kOfxImageEffectPluginPropGrouping, 0, "GLITCHLAB");

    gPropertySuite->propSetString(
        props, kOfxImageEffectPropSupportedContexts,
        0, kOfxImageEffectContextFilter);

    gPropertySuite->propSetString(
        props, kOfxImageEffectPropSupportedPixelDepths,
        0, kOfxBitDepthByte);

    gPropertySuite->propSetString(
        props, kOfxImageEffectPropSupportedPixelDepths,
        1, kOfxBitDepthShort);

    gPropertySuite->propSetString(
        props, kOfxImageEffectPropSupportedPixelDepths,
        2, kOfxBitDepthFloat);

    gPropertySuite->propSetInt(
        props, kOfxImageEffectPropSupportsTiles, 0, 0);

    return kOfxStatOK;
}

static OfxStatus describeInContext(OfxImageEffectHandle effect)
{
    OfxPropertySetHandle clipProps = nullptr;

    OfxStatus status = gEffectSuite->clipDefine(
        effect, kOfxImageEffectSimpleSourceClipName, &clipProps);

    if (status != kOfxStatOK)
        return status;

    gPropertySuite->propSetString(
        clipProps, kOfxImageEffectPropSupportedComponents,
        0, kOfxImageComponentRGBA);

    status = gEffectSuite->clipDefine(
        effect, kOfxImageEffectOutputClipName, &clipProps);

    if (status != kOfxStatOK)
        return status;

    gPropertySuite->propSetString(
        clipProps, kOfxImageEffectPropSupportedComponents,
        0, kOfxImageComponentRGBA);

    return kOfxStatOK;
}

static int bytesPerComponent(const char* depth)
{
    if (!depth)
        return 0;

    if (std::strcmp(depth, kOfxBitDepthByte) == 0)
        return 1;

    if (std::strcmp(depth, kOfxBitDepthShort) == 0)
        return 2;

    if (std::strcmp(depth, kOfxBitDepthFloat) == 0)
        return 4;

    return 0;
}

static OfxStatus render(
    OfxImageEffectHandle effect,
    OfxPropertySetHandle inArgs)
{
    OfxTime time = 0.0;
    OfxRectI window = {0, 0, 0, 0};

    if (gPropertySuite->propGetDouble(
        inArgs, kOfxPropTime, 0, &time) != kOfxStatOK)
        return kOfxStatFailed;

    if (gPropertySuite->propGetIntN(
        inArgs, kOfxImageEffectPropRenderWindow,
        4, &window.x1) != kOfxStatOK)
        return kOfxStatFailed;

    OfxImageClipHandle sourceClip = nullptr;
    OfxImageClipHandle outputClip = nullptr;

    if (gEffectSuite->clipGetHandle(
        effect, kOfxImageEffectSimpleSourceClipName,
        &sourceClip, nullptr) != kOfxStatOK)
        return kOfxStatFailed;

    if (gEffectSuite->clipGetHandle(
        effect, kOfxImageEffectOutputClipName,
        &outputClip, nullptr) != kOfxStatOK)
        return kOfxStatFailed;

    OfxPropertySetHandle sourceImage = nullptr;
    OfxPropertySetHandle outputImage = nullptr;

    OfxStatus status = gEffectSuite->clipGetImage(
        sourceClip, time, nullptr, &sourceImage);

    if (status != kOfxStatOK || !sourceImage)
        return status == kOfxStatOK ? kOfxStatFailed : status;

    status = gEffectSuite->clipGetImage(
        outputClip, time, nullptr, &outputImage);

    if (status != kOfxStatOK || !outputImage) {
        gEffectSuite->clipReleaseImage(sourceImage);
        return status == kOfxStatOK ? kOfxStatFailed : status;
    }

    auto releaseImages = [&]() {
        if (sourceImage)
            gEffectSuite->clipReleaseImage(sourceImage);
        if (outputImage)
            gEffectSuite->clipReleaseImage(outputImage);
    };

    void* sourceData = nullptr;
    void* outputData = nullptr;

    OfxRectI sourceBounds = {0, 0, 0, 0};
    OfxRectI outputBounds = {0, 0, 0, 0};

    int sourceRowBytes = 0;
    int outputRowBytes = 0;

    char* sourceDepth = nullptr;
    char* outputDepth = nullptr;
    char* sourceComponents = nullptr;
    char* outputComponents = nullptr;

    bool valid =
        gPropertySuite->propGetPointer(
            sourceImage, kOfxImagePropData, 0, &sourceData) == kOfxStatOK &&
        gPropertySuite->propGetPointer(
            outputImage, kOfxImagePropData, 0, &outputData) == kOfxStatOK &&
        gPropertySuite->propGetIntN(
            sourceImage, kOfxImagePropBounds, 4, &sourceBounds.x1) == kOfxStatOK &&
        gPropertySuite->propGetIntN(
            outputImage, kOfxImagePropBounds, 4, &outputBounds.x1) == kOfxStatOK &&
        gPropertySuite->propGetInt(
            sourceImage, kOfxImagePropRowBytes, 0, &sourceRowBytes) == kOfxStatOK &&
        gPropertySuite->propGetInt(
            outputImage, kOfxImagePropRowBytes, 0, &outputRowBytes) == kOfxStatOK &&
        gPropertySuite->propGetString(
            sourceImage, kOfxImageEffectPropPixelDepth, 0, &sourceDepth) == kOfxStatOK &&
        gPropertySuite->propGetString(
            outputImage, kOfxImageEffectPropPixelDepth, 0, &outputDepth) == kOfxStatOK &&
        gPropertySuite->propGetString(
            sourceImage, kOfxImageEffectPropComponents, 0, &sourceComponents) == kOfxStatOK &&
        gPropertySuite->propGetString(
            outputImage, kOfxImageEffectPropComponents, 0, &outputComponents) == kOfxStatOK;

    if (!valid || !sourceData || !outputData ||
        !sourceDepth || !outputDepth ||
        !sourceComponents || !outputComponents ||
        std::strcmp(sourceDepth, outputDepth) != 0 ||
        std::strcmp(sourceComponents, kOfxImageComponentRGBA) != 0 ||
        std::strcmp(outputComponents, kOfxImageComponentRGBA) != 0) {
        releaseImages();
        return kOfxStatErrImageFormat;
    }

    const int componentBytes = bytesPerComponent(sourceDepth);
    const int pixelBytes = componentBytes * 4;

    if (componentBytes == 0 ||
        sourceRowBytes == 0 || outputRowBytes == 0) {
        releaseImages();
        return kOfxStatErrImageFormat;
    }

    const int x1 = std::max(
        window.x1, std::max(sourceBounds.x1, outputBounds.x1));
    const int y1 = std::max(
        window.y1, std::max(sourceBounds.y1, outputBounds.y1));
    const int x2 = std::min(
        window.x2, std::min(sourceBounds.x2, outputBounds.x2));
    const int y2 = std::min(
        window.y2, std::min(sourceBounds.y2, outputBounds.y2));

    for (int y = y1; y < y2; ++y) {
        const auto* srcRow =
            static_cast<const std::uint8_t*>(sourceData) +
            static_cast<std::ptrdiff_t>(y - sourceBounds.y1) * sourceRowBytes +
            static_cast<std::ptrdiff_t>(x1 - sourceBounds.x1) * pixelBytes;

        auto* dstRow =
            static_cast<std::uint8_t*>(outputData) +
            static_cast<std::ptrdiff_t>(y - outputBounds.y1) * outputRowBytes +
            static_cast<std::ptrdiff_t>(x1 - outputBounds.x1) * pixelBytes;

        const std::size_t bytes =
            static_cast<std::size_t>(x2 - x1) * pixelBytes;

        std::memcpy(dstRow, srcRow, bytes);
    }

    releaseImages();
    return kOfxStatOK;
}

static OfxStatus pluginMain(
    const char* action,
    const void* handle,
    OfxPropertySetHandle inArgs,
    OfxPropertySetHandle)
{
    if (std::strcmp(action, kOfxActionLoad) == 0)
        return loadPlugin();

    if (std::strcmp(action, kOfxActionUnload) == 0) {
        gPropertySuite = nullptr;
        gEffectSuite = nullptr;
        gHost = nullptr;
        return kOfxStatOK;
    }

    if (std::strcmp(action, kOfxActionDescribe) == 0)
        return describe((OfxImageEffectHandle)handle);

    if (std::strcmp(action, kOfxImageEffectActionDescribeInContext) == 0)
        return describeInContext((OfxImageEffectHandle)handle);

    if (std::strcmp(action, kOfxImageEffectActionRender) == 0)
        return render((OfxImageEffectHandle)handle, inArgs);

    return kOfxStatReplyDefault;
}

static void setHost(OfxHost* host)
{
    gHost = host;
}

static OfxPlugin plugin = {
    kOfxImageEffectPluginApi,
    1,
    "com.glitchlab.mixedmedia.underground",
    0,
    1,
    setHost,
    pluginMain
};

OfxExport int OfxGetNumberOfPlugins(void)
{
    return 1;
}

OfxExport OfxPlugin* OfxGetPlugin(int index)
{
    return index == 0 ? &plugin : nullptr;
}
