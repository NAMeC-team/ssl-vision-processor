#pragma once

#ifdef BASLER_AVAILABLE
#include "cameradriver.h"
#include <pylon/PylonIncludes.h>
#include <pylon/BaslerUniversalInstantCamera.h>
using namespace Pylon;

class BaslerDriver : public CameraDriver {
public:
    explicit BaslerDriver(const CameraConfig& config);
    ~BaslerDriver() override;

    std::shared_ptr<RawImage> readImage() override;

    const PixelFormat format() override;

    double expectedFrametime() override;

    uint32_t getWidth() override;
    uint32_t getHeight() override;
    void setResolution(uint32_t width, uint32_t height) override;

    float getExposure() override;
    void setExposure(float exposure) override;

    float getGain() override;
    void setGain(float gain) override;

    float getGamma() override;
    void setGamma(float gamma) override;

    WhiteBalanceType getWhiteBalanceType() override;
    float getWhiteBalanceBlue() override;
    float getWhiteBalanceRed() override;
    void setWhiteBalance(WhiteBalanceType type, float blue, float red) override;

private:
    CBaslerUniversalInstantCamera _camera;
    double _captureFramerate;
};

#endif