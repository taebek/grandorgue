/*
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestMidiFileReader.h"

#include <cstdint>
#include <format>
#include <vector>

#include <wx/file.h>
#include <wx/filename.h>

#include "midi/GOMidiMap.h"
#include "midi/events/GOMidiEvent.h"
#include "midi/files/GOMidiFileReader.h"

#include "GOTestScope.h"

const std::string GOTestMidiFileReader::TEST_NAME = "GOTestMidiFileReader";

/** Appends a standard MIDI file chunk with the given type and content. */
static void append_chunk(
  const char *type,
  const std::vector<uint8_t> &content,
  std::vector<uint8_t> &ioData) {
  const unsigned len = content.size();

  ioData.insert(ioData.end(), type, type + 4);
  ioData.push_back((len >> 24) & 0xFF);
  ioData.push_back((len >> 16) & 0xFF);
  ioData.push_back((len >> 8) & 0xFF);
  ioData.push_back(len & 0xFF);
  ioData.insert(ioData.end(), content.begin(), content.end());
}

void GOTestMidiFileReader::TestLongSysExAndMetaEvents() {
  const unsigned nSysExDataBytes = 135; // the length takes 2 bytes
  const unsigned nTextBytes = 300;      // the length takes 2 bytes
  // 96 ticks per quarter note, 1 000 000 us per quarter note
  const std::vector<uint8_t> header = {0x00, 0x01, 0x00, 0x01, 0x00, 0x60};
  std::vector<uint8_t> track;
  std::vector<uint8_t> data;

  // tempo
  track.insert(track.end(), {0x00, 0xFF, 0x51, 0x03, 0x0F, 0x42, 0x40});
  // a long SysEx message: F0 <length> <data> F7
  track.insert(track.end(), {0x00, 0xF0, 0x81, 0x08});
  track.insert(track.end(), nSysExDataBytes, 0x01);
  track.push_back(0xF7);
  // a long text meta event
  track.insert(track.end(), {0x00, 0xFF, 0x01, 0x82, 0x2C});
  track.insert(track.end(), nTextBytes, 'a');
  // a note on channel 3 after a quarter note, then the note off
  track.insert(track.end(), {0x60, 0x92, 0x3C, 0x50});
  track.insert(track.end(), {0x60, 0x3C, 0x00});
  // end of track
  track.insert(track.end(), {0x00, 0xFF, 0x2F, 0x00});
  append_chunk("MThd", header, data);
  append_chunk("MTrk", track, data);

  const wxString path = wxFileName::CreateTempFileName(wxT("goMidiTest"));

  {
    wxFile file(path, wxFile::write);

    file.Write(data.data(), data.size());
  }

  GOMidiMap map;
  GOMidiFileReader reader(map);
  std::vector<GOMidiEvent> events;

  GOAssert(reader.Open(path), "the MIDI file should open");
  reader.ReadAllEvents(events);
  reader.Close();
  wxRemoveFile(path);

  GOAssert(
    events.size() == 2,
    std::format("2 note events should be read, got {}", events.size()));
  for (const GOMidiEvent &e : events) {
    GOAssert(
      e.GetMidiType() == GOMidiEvent::MIDI_NOTE && e.GetChannel() == 3
        && e.GetKey() == 0x3C,
      "the note events should be read after the long events");
  }
  GOAssert(
    events[0].GetValue() == 0x50 && events[1].GetValue() == 0,
    "the note on and the note off should be read in order");
  GOAssert(
    events[0].GetTime() == 1000 && events[1].GetTime() == 2000,
    std::format(
      "the tempo should be applied, got times {} and {}",
      events[0].GetTime().ToString().ToStdString(),
      events[1].GetTime().ToString().ToStdString()));
}

void GOTestMidiFileReader::run() { GO_RUN_TEST(TestLongSysExAndMetaEvents()) }
