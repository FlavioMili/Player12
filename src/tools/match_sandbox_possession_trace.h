// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <iosfwd>

class MatchEngine;

/** JSONL diagnostics plus per-tick recorder-on/off equivalence. The supplied
 * engines must start from the same setup and have no attached recorder. */
int tracePossessionPair(MatchEngine& observed, MatchEngine& reference,
                        double seconds, std::ostream& output);
