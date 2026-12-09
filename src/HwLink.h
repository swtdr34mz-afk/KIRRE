/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz */
#pragma once
/* HW LINK (live): the plugin's knobs turn the real synth's over MIDI. The table (src/HwLinkTable.h) says which CC or
 * NRPN carries each parameter, from the hardware's manual; src/HwLinkCore.h makes the bytes.
 *
 * HW LINK opens a MIDI output itself (the host decides where a plugin's own MIDI goes, and a VST3 passes none on).
 * FOLLOW on: the whole sound once, then whatever changes, 30 times a second at most. It only sends: the hardware's
 * sound is not read back. */
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <memory>
#include <vector>
#include "HwLinkCore.h"

namespace hw
{
class HwLink : private juce::Timer
{
public:
    /* device: "Subsequent 37"; app: the plugin's name (where the port and channel are kept); value: parameter p now */
    HwLink(juce::String deviceName, juce::String appName, std::vector<Entry> entries, std::function<float(int)> value)
        : device(std::move(deviceName)), app(std::move(appName)), table(std::move(entries)), get(std::move(value))
    {
        auto &s = settings();
        channel = juce::jlimit(1, 16, s.getIntValue("channel", 1));
        portName = s.getValue("port");
    }
    ~HwLink() override { stopTimer(); }

    static juce::StringArray ports()
    {
        juce::StringArray n;
        for (auto &d : juce::MidiOutput::getAvailableDevices())
            n.add(d.name);
        return n;
    }
    bool connect(const juce::String &name, juce::String &error)
    {
        out.reset();
        for (auto &d : juce::MidiOutput::getAvailableDevices())
            if (d.name == name)
                out = juce::MidiOutput::openDevice(d.identifier);
        if (out == nullptr) {
            error = "Could not open \"" + name + "\". On Windows only one program can use a MIDI port: close the others "
                    "that use it (the DAW's own MIDI output to it, another plugin), then try again.";
            return false;
        }
        portName = name;
        settings().setValue("port", name);
        return true;
    }
    void disconnect() { setFollow(false); out.reset(); }
    bool connected() const { return out != nullptr; }
    void setChannel(int c) { channel = juce::jlimit(1, 16, c); settings().setValue("channel", channel); sent.clear(); }
    int getChannel() const { return channel; }
    juce::String port() const { return portName; }
    const juce::String &deviceName() const { return device; }

    void setFollow(bool on)
    {
        follow = on && out != nullptr;
        sent.clear();                             /* (on: the whole sound first) */
        if (follow)
            startTimerHz(30);
        else
            stopTimer();
    }
    bool following() const { return follow; }
    void sendAll() { sent.clear(); timerCallback(); }

    std::unique_ptr<juce::Component> makePanel();

private:
    void timerCallback() override
    {
        if (out == nullptr)
            return;
        if (sent.size() != table.size())
            sent.assign(table.size(), -1);
        for (size_t i = 0; i < table.size(); i++) {
            const Entry &e = table[i];
            const int v = encode(e, get(e.prm), e.gate >= 0 ? get(e.gate) : 1.0f);
            if (v == sent[i])
                continue;
            sent[i] = v;
            auto m = message(e, v, channel);
            for (size_t k = 0; k + 2 < m.size(); k += 3)
                out->sendMessageNow(juce::MidiMessage(m[k], m[k + 1], m[k + 2]));
        }
        if (!follow)
            stopTimer();
    }

    juce::PropertiesFile &settings()
    {
        if (props == nullptr) {
            juce::PropertiesFile::Options o;
            o.applicationName = app + " HW LINK";
            o.filenameSuffix = ".settings";
            o.folderName = app;
            o.osxLibrarySubFolder = "Application Support";
            props = std::make_unique<juce::PropertiesFile>(o);
        }
        return *props;
    }

    juce::String device, app;
    std::vector<Entry> table;
    std::function<float(int)> get;
    std::vector<int> sent;
    std::unique_ptr<juce::MidiOutput> out;
    std::unique_ptr<juce::PropertiesFile> props;
    juce::String portName;
    int channel = 1;
    bool follow = false;
};

/* the window: port, channel, CONNECT, FOLLOW, SEND ALL */
inline std::unique_ptr<juce::Component> HwLink::makePanel()
{
    struct P : public juce::Component
    {
        HwLink &l;
        juce::ComboBox port, chan;
        juce::TextButton conn{"CONNECT"}, all{"SEND ALL"};
        juce::ToggleButton fol{"FOLLOW"};
        juce::Label info;
        explicit P(HwLink &link) : l(link)
        {
            auto names = HwLink::ports();
            port.addItemList(names, 1);
            port.setText(l.port(), juce::dontSendNotification);
            port.setTextWhenNothingSelected("MIDI output to the " + l.deviceName());
            for (int c = 1; c <= 16; c++)
                chan.addItem("Channel " + juce::String(c), c);
            chan.setSelectedId(l.getChannel(), juce::dontSendNotification);
            chan.onChange = [this] { l.setChannel(chan.getSelectedId()); };
            conn.onClick = [this] {
                juce::String err;
                if (l.connected()) {
                    l.disconnect();
                    say("Not connected.");
                } else if (l.connect(port.getText(), err))
                    say("Connected to " + l.port() + ". Set the " + l.deviceName() + " to receive CCs on this channel.");
                else
                    say(err);
                refresh();
            };
            fol.onClick = [this] {
                l.setFollow(fol.getToggleState());
                say(l.following() ? "FOLLOW: the whole sound is sent, then every knob you turn." : "FOLLOW off.");
                refresh();
            };
            all.onClick = [this] {
                l.sendAll();
                say("The whole sound sent.");
            };
            for (juce::Component *c : std::initializer_list<juce::Component *>{&port, &chan, &conn, &fol, &all, &info})
                addAndMakeVisible(c);
            info.setJustificationType(juce::Justification::topLeft);
            info.setFont(juce::FontOptions(13.0f));
            say(names.isEmpty() ? "No MIDI output found: connect the " + l.deviceName() + " by USB or a MIDI interface."
                                : "The plugin's knobs turn your " + l.deviceName() + "'s.");
            refresh();
            setSize(420, 150);
        }
        void say(const juce::String &s) { info.setText(s, juce::dontSendNotification); }
        void refresh()
        {
            conn.setButtonText(l.connected() ? "DISCONNECT" : "CONNECT");
            fol.setEnabled(l.connected());
            all.setEnabled(l.connected());
            fol.setToggleState(l.following(), juce::dontSendNotification);
        }
        void resized() override
        {
            auto r = getLocalBounds().reduced(10);
            auto row = r.removeFromTop(26);
            port.setBounds(row.removeFromLeft(250));
            row.removeFromLeft(8);
            chan.setBounds(row);
            r.removeFromTop(8);
            row = r.removeFromTop(26);
            conn.setBounds(row.removeFromLeft(120));
            row.removeFromLeft(8);
            fol.setBounds(row.removeFromLeft(100));
            row.removeFromLeft(8);
            all.setBounds(row.removeFromLeft(100));
            r.removeFromTop(8);
            info.setBounds(r);
        }
    };
    return std::make_unique<P>(*this);
}
} // namespace hw
