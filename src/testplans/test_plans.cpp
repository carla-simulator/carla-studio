// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "testplans/test_plans.h"

#include <QStringList>

namespace studio::testplans
{

namespace
{

constexpr const char *kSeeProtocol = "See the protocol document for parameters.";

QList<Region> build()
{
  QList<Region> r;

  r.append({"euro-ncap", "Euro NCAP",
    "https://www.euroncap.com/en/for-engineers/protocols/",
    {
      {"AEB Car-to-Car Rear (CCR)",
       "Sub-scenarios: CCRs (stationary target), CCRm (slower moving target), "
       "CCRb (braking lead vehicle)."},
      {"AEB Car-to-Car Front Turn-Across-Path (FTAP)",
       "Target vehicle turns across the path of the subject vehicle."},
      {"AEB Vulnerable Road User (VRU) - Pedestrian",
       "Includes far-side, near-side, obstructed child and longitudinal "
       "pedestrian scenarios (CPFA, CPNA, CPNC, CPLA)."},
      {"AEB VRU - Cyclist",
       "Includes far-side, near-side and longitudinal cyclist scenarios "
       "(CBFA, CBNA, CBLA)."},
      {"AEB VRU - Powered Two-Wheeler",
       "Rear stationary / braking and front turn-across-path scenarios."},
      {"Lane Support Systems (LSS) - LKA / LDW / ELK",
       "Lane Keep Assist, Lane Departure Warning, Emergency Lane Keeping "
       "(road edge, oncoming and overtaking vehicle)."},
      {"Speed Assist Systems (SAS)",
       "Speed limit information and speed limit control functions."},
      {"Driver State Monitoring (DSM)",
       "Detection of driver distraction and drowsiness."},
      {"Full-Width Frontal Crash", kSeeProtocol},
      {"Mobile Progressive Deformable Barrier (MPDB) Frontal Crash", kSeeProtocol},
      {"Side Impact - Barrier / Pole", kSeeProtocol},
      {"Whiplash", kSeeProtocol},
    }});

  r.append({"nhtsa", "NHTSA",
    "https://www.nhtsa.gov/laws-regulations/fmvss",
    {
      {"FMVSS-126 - Electronic Stability Control",
       "Sine-with-dwell steering manoeuvre."},
      {"FMVSS-127 - Automatic Emergency Braking",
       "Light-vehicle AEB including pedestrian AEB (final rule, 2024)."},
      {"FMVSS-208 - Occupant Crash Protection", "Frontal occupant protection."},
      {"FMVSS-214 - Side Impact Protection",
       "Moving deformable barrier and oblique pole tests."},
      {"NCAP - Frontal Crash",
       "56 km/h (35 mph) full-width rigid barrier."},
      {"NCAP - Side Crash (MDB / Pole)",
       "Moving deformable barrier at 62 km/h; oblique pole at 32 km/h."},
      {"NCAP - Rollover Resistance",
       "Static stability factor plus dynamic manoeuvre."},
      {"AEB - Pedestrian (NCAP 2024+)", "Part of the 2024 NCAP update."},
      {"NCAP - Forward Collision Warning (FCW)", "ADAS technology, 2024 NCAP update."},
      {"NCAP - Crash Imminent Braking (CIB)", "ADAS technology, 2024 NCAP update."},
      {"NCAP - Dynamic Brake Support (DBS)", "ADAS technology, 2024 NCAP update."},
      {"NCAP - Blind Spot Warning / Intervention (BSW / BSI)",
       "ADAS technology, 2024 NCAP update."},
      {"NCAP - Lane Departure Warning / Lane Keeping Support (LDW / LKS)",
       "ADAS technology, 2024 NCAP update."},
      {"FMVSS-135 - Light Vehicle Brake Systems", kSeeProtocol},
      {"FMVSS-111 - Rear Visibility", kSeeProtocol},
      {"FMVSS-138 - Tire Pressure Monitoring", kSeeProtocol},
    }});

  r.append({"iihs", "IIHS (US)",
    "https://www.iihs.org/ratings/about-our-tests",
    {
      {"Front Crash Prevention - Vehicle-to-Vehicle", kSeeProtocol},
      {"Front Crash Prevention - Vehicle-to-Pedestrian", kSeeProtocol},
      {"Moderate Overlap Frontal", kSeeProtocol},
      {"Small Overlap Frontal", kSeeProtocol},
      {"Side Impact", kSeeProtocol},
      {"Roof Strength", kSeeProtocol},
      {"Headlights", kSeeProtocol},
    }});

  r.append({"c-ncap", "C-NCAP (China)",
    "https://www.c-ncap.org.cn/",
    {
      {"Occupant Protection", kSeeProtocol},
      {"Vulnerable Road User Protection", kSeeProtocol},
      {"Active Safety - AEB", kSeeProtocol},
      {"Active Safety - Lane Support", kSeeProtocol},
    }});

  r.append({"jncap", "JNCAP (Japan)",
    "https://www.nasva.go.jp/",
    {
      {"Collision Safety Performance", kSeeProtocol},
      {"Preventive Safety - AEB (Vehicle / Pedestrian)", kSeeProtocol},
      {"Preventive Safety - Lane Departure Prevention", kSeeProtocol},
      {"Pedal Misapplication Acceleration Control", kSeeProtocol},
    }});

  r.append({"ancap", "ANCAP (AU / NZ)",
    "https://www.ancap.com.au/",
    {
      {"Adult Occupant Protection", kSeeProtocol},
      {"Child Occupant Protection", kSeeProtocol},
      {"Vulnerable Road User Protection", kSeeProtocol},
      {"Safety Assist", kSeeProtocol},
    }});

  r.append({"kncap", "KNCAP (Korea)",
    "https://www.kncap.org/",
    {
      {"Crashworthiness", kSeeProtocol},
      {"Pedestrian Protection", kSeeProtocol},
      {"Active Safety - AEB / LKAS", kSeeProtocol},
    }});

  r.append({"bharat-ncap", "Bharat NCAP (India)",
    "https://bncap.morth.gov.in/",
    {
      {"Adult Occupant Protection", kSeeProtocol},
      {"Child Occupant Protection", kSeeProtocol},
      {"Safety Assist Technologies", kSeeProtocol},
    }});

  r.append({"asean-ncap", "ASEAN NCAP",
    "https://www.aseancap.org/",
    {
      {"Adult Occupant Protection", kSeeProtocol},
      {"Child Occupant Protection", kSeeProtocol},
      {"Safety Assist", kSeeProtocol},
      {"Motorcycle Safety", kSeeProtocol},
    }});

  r.append({"latin-ncap", "Latin NCAP",
    "https://www.latinncap.com/",
    {
      {"Adult Occupant Protection", kSeeProtocol},
      {"Child Occupant Protection", kSeeProtocol},
      {"Pedestrian Protection", kSeeProtocol},
      {"Safety Assist - AEB / LSS", kSeeProtocol},
    }});

  r.append({"unece", "UNECE",
    "https://unece.org/transport/vehicle-regulations",
    {
      {"R79 - Steering Equipment", kSeeProtocol},
      {"R152 - Advanced Emergency Braking System (AEBS), M1/N1", kSeeProtocol},
      {"R157 - Automated Lane Keeping Systems (ALKS)", kSeeProtocol},
      {"R171 - Driver Control Assistance Systems (DCAS)", kSeeProtocol},
    }});

  return r;
}

}  // namespace

const QList<Region> &regions()
{
  static const QList<Region> kRegions = build();
  return kRegions;
}

QStringList protocolNames(const QString &regionId)
{
  QStringList out;
  for (const Region &region : regions()) {
    if (region.id != regionId) continue;
    for (const Protocol &p : region.protocols) out << p.name;
  }
  return out;
}

}  // namespace studio::testplans
