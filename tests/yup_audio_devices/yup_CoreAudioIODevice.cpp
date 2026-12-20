/*
  ==============================================================================

   This file is part of the YUP library.
   Copyright (c) 2025 - kunitoki@gmail.com

   YUP is an open source library subject to open-source licensing.

   The code included in this file is provided under the terms of the ISC license
   http://www.isc.org/downloads/software-support-policy/isc-license. Permission
   to use, copy, modify, and/or distribute this software for any purpose with or
   without fee is hereby granted provided that the above copyright notice and
   this permission notice appear in all copies.

   YUP IS PROVIDED "AS IS" WITHOUT ANY WARRANTY, AND ALL WARRANTIES, WHETHER
   EXPRESSED OR IMPLIED, INCLUDING MERCHANTABILITY AND FITNESS FOR PURPOSE, ARE
   DISCLAIMED.

  ==============================================================================
*/

#include <gtest/gtest.h>

#include <yup_audio_devices/yup_audio_devices.h>

#include <memory>

using namespace yup;

#if YUP_MAC

namespace
{
class CoreAudioIODeviceTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        type.reset (AudioIODeviceType::createAudioIODeviceType_CoreAudio());
        ASSERT_NE (type, nullptr);

        type->scanForDevices();

        const auto outputs = type->getDeviceNames (false);
        if (outputs.isEmpty())
            GTEST_SKIP() << "No CoreAudio output device";

        const auto name = outputs[type->getDefaultDeviceIndex (false)];
        device.reset (type->createDevice (name, {}));

        if (device == nullptr)
            GTEST_SKIP() << "The default CoreAudio output device could not be created";
    }

    void TearDown() override
    {
        if (device != nullptr)
            device->close();
    }

    String openWithBufferSize (int bufferSize)
    {
        BigInteger outputs;
        outputs.setRange (0, jmin (2, device->getOutputChannelNames().size()), true);
        return device->open ({}, outputs, device->getCurrentSampleRate(), bufferSize);
    }

    std::unique_ptr<AudioIODeviceType> type;
    std::unique_ptr<AudioIODevice> device;
};
} // namespace

TEST_F (CoreAudioIODeviceTests, ReportsTheBufferSizeTheDeviceAccepted)
{
    const auto sizes = device->getAvailableBufferSizes();
    ASSERT_FALSE (sizes.isEmpty());

    const int requested = sizes[0] == 256 ? 512 : 256;
    if (! sizes.contains (requested))
        GTEST_SKIP() << "The device does not offer a buffer size of " << requested;

    ASSERT_TRUE (openWithBufferSize (requested).isEmpty());
    EXPECT_EQ (device->getCurrentBufferSizeSamples(), requested);
}

TEST_F (CoreAudioIODeviceTests, ReportsTheDeviceBufferSizeWhenTheRequestIsDeclined)
{
    // CoreAudio clamps a frame size outside kAudioDevicePropertyBufferFrameSizeRange without
    // returning an error, so the device runs with a smaller buffer than the one requested. The
    // device must report what it actually runs with: that is the number of frames each callback
    // receives, and what its internal buffers are sized for. Nothing is started here, so a wrong
    // answer fails the test instead of overrunning those buffers.
    const int requested = 1 << 20;

    const auto sizes = device->getAvailableBufferSizes();
    ASSERT_FALSE (sizes.isEmpty());
    for (const auto size : sizes)
        ASSERT_LT (size, requested);

    ASSERT_TRUE (openWithBufferSize (requested).isEmpty());

    const int current = device->getCurrentBufferSizeSamples();
    EXPECT_GT (current, 0);
    EXPECT_LT (current, requested);
}

#endif
