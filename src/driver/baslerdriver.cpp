#include "baslerdriver.h"

#ifdef BASLER_AVAILABLE
#include <pylon/PylonIncludes.h>
using namespace Pylon;
using namespace std;

#include "cameradriver.h"

bool checkCameraAvailable() {
    try {
        DeviceInfoList_t devices;
        CTlFactory::GetInstance().EnumerateDevices(devices);
        if (devices.empty()) {
            cerr << "Error : no remaining Basler cameras available !" << endl;
            return false;
        }
        return true;
    } catch (const GenericException& e) {
        cerr << "An exception occurred :" << e.GetDescription() << endl;
    }
    return false;
}

BaslerDriver::BaslerDriver(const CameraConfig &config) {
    checkCameraAvailable();
    try {
        CTlFactory& tlFactory = CTlFactory::GetInstance();
        DeviceInfoList_t devices;

        DeviceInfoList_t filter;
        CDeviceInfo info;
        auto name = to_string(config.hardwareId);
        VP_LOG("requested camera name: " << name);
        info.SetUserDefinedName(name.c_str());
        filter.push_back(info);

        tlFactory.EnumerateDevices(devices, filter);
        VP_LOG("user defined name: " << devices[0].GetUserDefinedName());
        _camera.Attach(tlFactory.CreateDevice(devices[0]));
        _camera.Open();
        // real camera
        _camera.PixelFormat.SetValue(Basler_UniversalCameraParams::PixelFormat_BayerRG8);
        _captureFramerate = _camera.AcquisitionFrameRate.GetValue();
        _camera.UserSetSelector.SetValue(Basler_UniversalCameraParams::UserSetSelector_UserSet1);
        _camera.UserSetLoad();
        // emulated camera
        // _camera.PixelFormat.SetValue(Basler_UniversalCameraParams::PixelFormat_BayerRG8);
        // _camera.TestImageSelector.SetValue(Basler_UniversalCameraParams::TestImageSelector_Off);
        // _camera.ImageFileMode.SetValue(Basler_UniversalCameraParams::ImageFileMode_On);
        // _camera.ImageFilename.SetValue("/home/wanchai/Downloads/IMG_6706.png");
        // _camera.Width.SetValue(2880);
        // _camera.Height.SetValue(2160);
        // _captureFramerate = 1 / 60.0;
        _camera.StartGrabbing();
        VP_LOG("[basler] Created camera");
    } catch (const GenericException& e) {
        cerr << "An exception occurred : " << e.GetDescription() << endl;
    }
}

std::shared_ptr<RawImage> BaslerDriver::readImage() {
    // VP_LOG("[basler] Retrieving image");
    try {
        CBaslerUniversalGrabResultPtr ptrGrabResult;
        _camera.RetrieveResult(100, ptrGrabResult, TimeoutHandling_Return);
        if (ptrGrabResult->GrabSucceeded())
        {
            // VP_LOG("[basler] Obtained image");
            // Some camera models use a GenICam Generic Data Container (GenDC) format.
            // For single grabbed images, a data component is emulated automatically.
            // pylon provides a data component wrapper to handle both cases uniformly.
            CPylonDataComponent imageDataComponent = ptrGrabResult->GetFirstImageDataComponent();
            // Access the image data.
            const auto pImageBuffer = static_cast<unsigned char*>(imageDataComponent.GetData());
            const int width = static_cast<int>(imageDataComponent.GetWidth());
            const int height = static_cast<int>(imageDataComponent.GetHeight());
            return std::make_shared<RawImage>(&PixelFormat::RGGB8, width / 2, height / 2, pImageBuffer);
        }

        cout << "Error: " << std::hex << ptrGrabResult->GetErrorCode() << std::dec << " " << ptrGrabResult->GetErrorDescription() << endl;
    } catch (const GenericException& e) {
        cerr << "An exception occurred" << e.GetDescription() << endl;
    }
    return std::make_shared<RawImage>(&PixelFormat::RGGB8, this->getWidth() / 2, this->getHeight() / 2, "dummy");
}

const PixelFormat BaslerDriver::format() {
    return PixelFormat::RGGB8;
}

double BaslerDriver::expectedFrametime() {
    return _captureFramerate;
}

uint32_t BaslerDriver::getWidth() {
    return static_cast<uint32_t>(_camera.Width.GetValue());
}

uint32_t BaslerDriver::getHeight() {
    return static_cast<uint32_t>(_camera.Height.GetValue());
}

float BaslerDriver::getGain() {
    return static_cast<float>(_camera.Gain.GetValue());
}

float BaslerDriver::getGamma() {
    return static_cast<float>(_camera.Gamma.GetValue());
}

float BaslerDriver::getExposure() {
    return static_cast<float>(_camera.ExposureTime.GetValue());
}

float BaslerDriver::getWhiteBalanceRed() {
    _camera.BalanceRatioSelector.SetValue(Basler_UniversalCameraParams::BalanceRatioSelector_Red);
    return static_cast<float>(_camera.BalanceRatio.GetValue());
}

float BaslerDriver::getWhiteBalanceBlue() {
    _camera.BalanceRatioSelector.SetValue(Basler_UniversalCameraParams::BalanceRatioSelector_Blue);
    return static_cast<float>(_camera.BalanceRatio.GetValue());
}

// unimplemented
WhiteBalanceType BaslerDriver::getWhiteBalanceType() { return WhiteBalanceType_AutoIndoor; /* todo */ }

void BaslerDriver::setGain(float gain) {
    _camera.Gain.SetValue(gain);
}

void BaslerDriver::setGamma(float gamma) {
    _camera.Gamma.SetValue(gamma);
}

void BaslerDriver::setExposure(float exposure) {
    _camera.ExposureTime.SetValue(exposure);
}

void BaslerDriver::setWhiteBalance(WhiteBalanceType type, float blue, float red) {
    _camera.BalanceRatioSelector.SetValue(Basler_UniversalCameraParams::BalanceRatioSelector_Blue);
    _camera.BalanceRatio.SetValue(blue);
    _camera.BalanceRatioSelector.SetValue(Basler_UniversalCameraParams::BalanceRatioSelector_Red);
    _camera.BalanceRatio.SetValue(red);
}

void BaslerDriver::setResolution(uint32_t width, uint32_t height) {
    _camera.Width.SetValue(width);
    _camera.Height.SetValue(height);
}

BaslerDriver::~BaslerDriver() {
    _camera.Close();
}

#endif
