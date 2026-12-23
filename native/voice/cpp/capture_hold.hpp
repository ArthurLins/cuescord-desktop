#pragma once
#include <api/audio/audio_device.h>

#include <optional>
#include <utility>

// WebRTC stops the capture endpoint together with its last sending stream, so changing
// rooms would close and reopen the microphone. While a room is being closed on purpose,
// this module ignores that single request. Every other call, including a stop made by the
// engine, device selection or shutdown, reaches the device unchanged.
class CaptureHold : public webrtc::AudioDeviceModule {
  const webrtc::scoped_refptr<webrtc::AudioDeviceModule> device;
  bool held = false;  // Worker thread only, like recording control itself.

 public:
  explicit CaptureHold(webrtc::scoped_refptr<webrtc::AudioDeviceModule> device)
      : device(std::move(device)) {}
  void hold(bool value) { held = value; }
  int32_t StopRecording() override { return held ? 0 : device->StopRecording(); }

  int32_t ActiveAudioLayer(AudioLayer* layer) const override {
    return device->ActiveAudioLayer(layer);
  }
  int32_t RegisterAudioCallback(webrtc::AudioTransport* callback) override {
    return device->RegisterAudioCallback(callback);
  }
  int32_t Init() override { return device->Init(); }
  int32_t Terminate() override { return device->Terminate(); }
  bool Initialized() const override { return device->Initialized(); }
  int16_t PlayoutDevices() override { return device->PlayoutDevices(); }
  int16_t RecordingDevices() override { return device->RecordingDevices(); }
  int32_t PlayoutDeviceName(uint16_t index, char name[webrtc::kAdmMaxDeviceNameSize],
                            char guid[webrtc::kAdmMaxGuidSize]) override {
    return device->PlayoutDeviceName(index, name, guid);
  }
  int32_t RecordingDeviceName(uint16_t index, char name[webrtc::kAdmMaxDeviceNameSize],
                              char guid[webrtc::kAdmMaxGuidSize]) override {
    return device->RecordingDeviceName(index, name, guid);
  }
  int32_t SetPlayoutDevice(uint16_t index) override { return device->SetPlayoutDevice(index); }
  int32_t SetPlayoutDevice(WindowsDeviceType type) override {
    return device->SetPlayoutDevice(type);
  }
  int32_t SetRecordingDevice(uint16_t index) override { return device->SetRecordingDevice(index); }
  int32_t SetRecordingDevice(WindowsDeviceType type) override {
    return device->SetRecordingDevice(type);
  }
  int32_t PlayoutIsAvailable(bool* available) override {
    return device->PlayoutIsAvailable(available);
  }
  int32_t InitPlayout() override { return device->InitPlayout(); }
  bool PlayoutIsInitialized() const override { return device->PlayoutIsInitialized(); }
  int32_t RecordingIsAvailable(bool* available) override {
    return device->RecordingIsAvailable(available);
  }
  int32_t InitRecording() override { return device->InitRecording(); }
  bool RecordingIsInitialized() const override { return device->RecordingIsInitialized(); }
  int32_t StartPlayout() override { return device->StartPlayout(); }
  int32_t StopPlayout() override { return device->StopPlayout(); }
  bool Playing() const override { return device->Playing(); }
  int32_t StartRecording() override { return device->StartRecording(); }
  bool Recording() const override { return device->Recording(); }
  int32_t InitSpeaker() override { return device->InitSpeaker(); }
  bool SpeakerIsInitialized() const override { return device->SpeakerIsInitialized(); }
  int32_t InitMicrophone() override { return device->InitMicrophone(); }
  bool MicrophoneIsInitialized() const override { return device->MicrophoneIsInitialized(); }
  int32_t SpeakerVolumeIsAvailable(bool* available) override {
    return device->SpeakerVolumeIsAvailable(available);
  }
  int32_t SetSpeakerVolume(uint32_t volume) override { return device->SetSpeakerVolume(volume); }
  int32_t SpeakerVolume(uint32_t* volume) const override { return device->SpeakerVolume(volume); }
  int32_t MaxSpeakerVolume(uint32_t* volume) const override {
    return device->MaxSpeakerVolume(volume);
  }
  int32_t MinSpeakerVolume(uint32_t* volume) const override {
    return device->MinSpeakerVolume(volume);
  }
  int32_t MicrophoneVolumeIsAvailable(bool* available) override {
    return device->MicrophoneVolumeIsAvailable(available);
  }
  int32_t SetMicrophoneVolume(uint32_t volume) override {
    return device->SetMicrophoneVolume(volume);
  }
  int32_t MicrophoneVolume(uint32_t* volume) const override {
    return device->MicrophoneVolume(volume);
  }
  int32_t MaxMicrophoneVolume(uint32_t* volume) const override {
    return device->MaxMicrophoneVolume(volume);
  }
  int32_t MinMicrophoneVolume(uint32_t* volume) const override {
    return device->MinMicrophoneVolume(volume);
  }
  int32_t SpeakerMuteIsAvailable(bool* available) override {
    return device->SpeakerMuteIsAvailable(available);
  }
  int32_t SetSpeakerMute(bool enable) override { return device->SetSpeakerMute(enable); }
  int32_t SpeakerMute(bool* enabled) const override { return device->SpeakerMute(enabled); }
  int32_t MicrophoneMuteIsAvailable(bool* available) override {
    return device->MicrophoneMuteIsAvailable(available);
  }
  int32_t SetMicrophoneMute(bool enable) override { return device->SetMicrophoneMute(enable); }
  int32_t MicrophoneMute(bool* enabled) const override { return device->MicrophoneMute(enabled); }
  int32_t StereoPlayoutIsAvailable(bool* available) const override {
    return device->StereoPlayoutIsAvailable(available);
  }
  int32_t SetStereoPlayout(bool enable) override { return device->SetStereoPlayout(enable); }
  int32_t StereoPlayout(bool* enabled) const override { return device->StereoPlayout(enabled); }
  int32_t StereoRecordingIsAvailable(bool* available) const override {
    return device->StereoRecordingIsAvailable(available);
  }
  int32_t SetStereoRecording(bool enable) override { return device->SetStereoRecording(enable); }
  int32_t StereoRecording(bool* enabled) const override { return device->StereoRecording(enabled); }
  int32_t PlayoutDelay(uint16_t* delay) const override { return device->PlayoutDelay(delay); }
  bool BuiltInAECIsAvailable() const override { return device->BuiltInAECIsAvailable(); }
  bool BuiltInAGCIsAvailable() const override { return device->BuiltInAGCIsAvailable(); }
  bool BuiltInNSIsAvailable() const override { return device->BuiltInNSIsAvailable(); }
  int32_t EnableBuiltInAEC(bool enable) override { return device->EnableBuiltInAEC(enable); }
  int32_t EnableBuiltInAGC(bool enable) override { return device->EnableBuiltInAGC(enable); }
  int32_t EnableBuiltInNS(bool enable) override { return device->EnableBuiltInNS(enable); }
  int32_t GetPlayoutUnderrunCount() const override { return device->GetPlayoutUnderrunCount(); }
  std::optional<Stats> GetStats() const override { return device->GetStats(); }
};
