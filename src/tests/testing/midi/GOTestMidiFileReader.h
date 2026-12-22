/*
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOTESTMIDIFILEREADER_H
#define GOTESTMIDIFILEREADER_H

#include "GOTest.h"

class GOTestMidiFileReader : public GOTest {
private:
  static const std::string TEST_NAME;

  /**
   * Checks that SysEx and meta events longer than 127 bytes, whose lengths
   * take two bytes as variable-length quantities, do not break reading the
   * following events.
   */
  void TestLongSysExAndMetaEvents();

public:
  std::string GetName() override { return TEST_NAME; }
  void run() override;
};

#endif /* GOTESTMIDIFILEREADER_H */
