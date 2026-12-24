/*
 @licstart  The following is the entire license notice for the JavaScript code in this file.

 The MIT License (MIT)

 Copyright (C) 1997-2020 by Dimitri van Heesch

 Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 and associated documentation files (the "Software"), to deal in the Software without restriction,
 including without limitation the rights to use, copy, modify, merge, publish, distribute,
 sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all copies or
 substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
 BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
 DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

 @licend  The above is the entire license notice for the JavaScript code in this file
*/
var NAVTREE =
[
  [ "Player12", "index.html", [
    [ "Save migrations and save protocol", "index.html", "index" ],
    [ "Contributing to Player12", "md_CONTRIBUTING.html", [
      [ "Choose a starting point", "md_CONTRIBUTING.html#autotoc_md13", null ],
      [ "Your first pull request", "md_CONTRIBUTING.html#autotoc_md14", null ],
      [ "Set up for code changes", "md_CONTRIBUTING.html#autotoc_md15", null ],
      [ "Check your change", "md_CONTRIBUTING.html#autotoc_md16", null ],
      [ "Code and documentation conventions", "md_CONTRIBUTING.html#autotoc_md17", null ],
      [ "Names, credit and licence", "md_CONTRIBUTING.html#autotoc_md18", null ]
    ] ],
    [ "Contributors", "md_CONTRIBUTORS.html", [
      [ "Add your name", "md_CONTRIBUTORS.html#autotoc_md20", null ]
    ] ],
    [ "AI Guidelines", "md_AI__GUIDELINES.html", [
      [ "1. The Core Philosophy", "md_AI__GUIDELINES.html#autotoc_md22", null ],
      [ "2. Mandatory Declaration", "md_AI__GUIDELINES.html#autotoc_md23", null ],
      [ "3. Expectations for Reviewers", "md_AI__GUIDELINES.html#autotoc_md24", null ],
      [ "4. Expectations for AI Agents", "md_AI__GUIDELINES.html#autotoc_md25", null ]
    ] ],
    [ "Architecture", "md_docs_2ARCHITECTURE.html", [
      [ "Build targets", "md_docs_2ARCHITECTURE.html#autotoc_md27", null ],
      [ "Core model", "md_docs_2ARCHITECTURE.html#autotoc_md28", null ],
      [ "Match engine and scheduling", "md_docs_2ARCHITECTURE.html#autotoc_md29", null ],
      [ "Persistence", "md_docs_2ARCHITECTURE.html#autotoc_md30", null ],
      [ "Controller", "md_docs_2ARCHITECTURE.html#autotoc_md31", null ],
      [ "GUI", "md_docs_2ARCHITECTURE.html#autotoc_md32", null ],
      [ "Balance lab", "md_docs_2ARCHITECTURE.html#autotoc_md33", null ],
      [ "Tests", "md_docs_2ARCHITECTURE.html#autotoc_md34", null ]
    ] ],
    [ "Reproducible builds", "md_docs_2development_2builds.html", [
      [ "Presets", "md_docs_2development_2builds.html#autotoc_md36", null ],
      [ "clang-tidy", "md_docs_2development_2builds.html#autotoc_md37", null ],
      [ "Dependency updates", "md_docs_2development_2builds.html#autotoc_md38", null ]
    ] ],
    [ "Design notes recovered from Spec Kitty", "md_docs_2development_2design-notes.html", [
      [ "Source provenance", "md_docs_2development_2design-notes.html#autotoc_md40", null ],
      [ "Rationale that still applies", "md_docs_2development_2design-notes.html#autotoc_md41", null ],
      [ "Planned contracts versus current implementation", "md_docs_2development_2design-notes.html#autotoc_md42", null ],
      [ "This documentation and extension pass", "md_docs_2development_2design-notes.html#autotoc_md43", null ]
    ] ],
    [ "Extending and modding", "md_docs_2development_2extending-and-modding.html", [
      [ "Edit data without rebuilding", "md_docs_2development_2extending-and-modding.html#autotoc_md45", null ],
      [ "Per-match settings for C++ tools", "md_docs_2development_2extending-and-modding.html#autotoc_md46", null ],
      [ "Choose the smallest behavior extension", "md_docs_2development_2extending-and-modding.html#autotoc_md47", null ],
      [ "Validate a behavior change", "md_docs_2development_2extending-and-modding.html#autotoc_md48", null ]
    ] ],
    [ "Match engine: implementation and rationale", "md_docs_2development_2match-engine.html", [
      [ "Ownership and data flow", "md_docs_2development_2match-engine.html#autotoc_md50", null ],
      [ "Coordinates and clocks", "md_docs_2development_2match-engine.html#autotoc_md51", null ],
      [ "One authoritative simulation step", "md_docs_2development_2match-engine.html#autotoc_md52", [
        [ "Round the pitch", "md_docs_2development_2match-engine.html#autotoc_md53", null ],
        [ "Training pitches", "md_docs_2development_2match-engine.html#autotoc_md54", null ],
        [ "Training sessions", "md_docs_2development_2match-engine.html#autotoc_md55", null ]
      ] ],
      [ "Choosing an advance API", "md_docs_2development_2match-engine.html#autotoc_md56", null ],
      [ "Ball flight, contacts and rules", "md_docs_2development_2match-engine.html#autotoc_md57", [
        [ "Calibrating finishing without changing keeper reach", "md_docs_2development_2match-engine.html#autotoc_md58", null ]
      ] ],
      [ "Determinism, replay and observation", "md_docs_2development_2match-engine.html#autotoc_md59", null ],
      [ "Implementation map and checks", "md_docs_2development_2match-engine.html#autotoc_md60", null ]
    ] ],
    [ "Player behavior: from attributes to actions", "md_docs_2development_2player-behavior.html", [
      [ "Persistent player versus match slot", "md_docs_2development_2player-behavior.html#autotoc_md62", [
        [ "Habits and taught positions", "md_docs_2development_2player-behavior.html#autotoc_md63", null ]
      ] ],
      [ "Behavior between matches", "md_docs_2development_2player-behavior.html#autotoc_md64", null ],
      [ "Team phase and coordinated assignments", "md_docs_2development_2player-behavior.html#autotoc_md65", null ],
      [ "Shape, roles and duties", "md_docs_2development_2player-behavior.html#autotoc_md66", null ],
      [ "Off-ball intentions and physical movement", "md_docs_2development_2player-behavior.html#autotoc_md67", null ],
      [ "On-ball choice and execution", "md_docs_2development_2player-behavior.html#autotoc_md68", null ],
      [ "Defending, keepers and external control", "md_docs_2development_2player-behavior.html#autotoc_md69", null ],
      [ "Reproducing a suspicious decision", "md_docs_2development_2player-behavior.html#autotoc_md70", null ]
    ] ],
    [ "Possession migration close-out", "md_docs_2development_2possession-validation.html", [
      [ "Evidence and reproduction", "md_docs_2development_2possession-validation.html#autotoc_md72", null ],
      [ "Scenario coverage", "md_docs_2development_2possession-validation.html#autotoc_md73", null ],
      [ "Ownership and compatibility audit", "md_docs_2development_2possession-validation.html#autotoc_md74", null ],
      [ "Remaining acceptance and follow-ups", "md_docs_2development_2possession-validation.html#autotoc_md75", null ]
    ] ],
    [ "Possession architecture", "md_docs_2development_2possession.html", [
      [ "Storage and mutation ownership", "md_docs_2development_2possession.html#autotoc_md77", null ],
      [ "Read queries and compatibility meanings", "md_docs_2development_2possession.html#autotoc_md78", null ],
      [ "Foot-control policy", "md_docs_2development_2possession.html#autotoc_md79", [
        [ "Claim expiry", "md_docs_2development_2possession.html#autotoc_md80", null ]
      ] ],
      [ "Friendly collection and receiver preference", "md_docs_2development_2possession.html#autotoc_md81", null ],
      [ "Version selection and persistence", "md_docs_2development_2possession.html#autotoc_md82", null ],
      [ "Boundary checks and diagnostics", "md_docs_2development_2possession.html#autotoc_md83", null ]
    ] ],
    [ "Building and releasing desktop packages", "md_docs_2development_2release.html", [
      [ "Development builds for main commits", "md_docs_2development_2release.html#autotoc_md88", null ],
      [ "Cutting a release", "md_docs_2development_2release.html#autotoc_md89", null ],
      [ "What each job does", "md_docs_2development_2release.html#autotoc_md90", null ],
      [ "Package layout and runtime paths", "md_docs_2development_2release.html#autotoc_md91", [
        [ "Crash reports and save recovery", "md_docs_2development_2release.html#autotoc_md92", null ]
      ] ],
      [ "Building a package locally (Linux)", "md_docs_2development_2release.html#autotoc_md93", null ],
      [ "Known limitations", "md_docs_2development_2release.html#autotoc_md94", null ]
    ] ],
    [ "Runtime editor architecture", "md_docs_2development_2runtime-editor.html", [
      [ "Persistence", "md_docs_2development_2runtime-editor.html#autotoc_md96", null ],
      [ "Runtime replacement", "md_docs_2development_2runtime-editor.html#autotoc_md97", null ],
      [ "Preserving custom data", "md_docs_2development_2runtime-editor.html#autotoc_md98", null ],
      [ "Extending a page or feature", "md_docs_2development_2runtime-editor.html#autotoc_md99", null ],
      [ "Checks", "md_docs_2development_2runtime-editor.html#autotoc_md100", null ]
    ] ],
    [ "Sandbox activity and Tools pages", "md_docs_2development_2sandbox-activities.html", [
      [ "Validation", "md_docs_2development_2sandbox-activities.html#autotoc_md102", null ],
      [ "Matches", "md_docs_2development_2sandbox-activities.html#autotoc_md103", null ],
      [ "Running a drill", "md_docs_2development_2sandbox-activities.html#autotoc_md104", null ],
      [ "Scrollbars", "md_docs_2development_2sandbox-activities.html#autotoc_md105", null ],
      [ "True View", "md_docs_2development_2sandbox-activities.html#autotoc_md106", null ],
      [ "Technique Bench", "md_docs_2development_2sandbox-activities.html#autotoc_md107", null ],
      [ "Contact Difficulty", "md_docs_2development_2sandbox-activities.html#autotoc_md108", null ],
      [ "Live training sessions", "md_docs_2development_2sandbox-activities.html#autotoc_md109", null ],
      [ "Drill Measure", "md_docs_2development_2sandbox-activities.html#autotoc_md110", null ],
      [ "Shot Map", "md_docs_2development_2sandbox-activities.html#autotoc_md111", null ],
      [ "Embedded recordings and analysis", "md_docs_2development_2sandbox-activities.html#autotoc_md112", null ]
    ] ],
    [ "Shared Sandbox engine settings", "md_docs_2development_2sandbox-engine-settings.html", [
      [ "Validation", "md_docs_2development_2sandbox-engine-settings.html#autotoc_md114", null ]
    ] ],
    [ "Sandbox sidebar", "md_docs_2development_2sandbox-sidebar.html", null ],
    [ "Sandbox splash", "md_docs_2development_2sandbox-splash.html", [
      [ "Timing", "md_docs_2development_2sandbox-splash.html#autotoc_md117", null ],
      [ "Validation", "md_docs_2development_2sandbox-splash.html#autotoc_md118", null ]
    ] ],
    [ "Tests and tools", "md_docs_2development_2testing.html", [
      [ "Lanes, labels and shards", "md_docs_2development_2testing.html#autotoc_md120", null ],
      [ "Shared fixtures (<tt>test/support/test_worlds.h</tt>)", "md_docs_2development_2testing.html#autotoc_md121", null ],
      [ "Run one area first", "md_docs_2development_2testing.html#autotoc_md122", null ],
      [ "Balance lab", "md_docs_2development_2testing.html#autotoc_md123", null ],
      [ "Screenshots", "md_docs_2development_2testing.html#autotoc_md124", null ],
      [ "Performance benchmarks", "md_docs_2development_2testing.html#autotoc_md125", null ],
      [ "Historical calibration failures", "md_docs_2development_2testing.html#autotoc_md126", null ]
    ] ],
    [ "Website documentation rendering", "md_docs_2development_2website.html", [
      [ "Lists and code examples", "md_docs_2development_2website.html#autotoc_md128", null ],
      [ "Diagram sizing and themes", "md_docs_2development_2website.html#autotoc_md129", null ],
      [ "Rendering repair walkthrough", "md_docs_2development_2website.html#autotoc_md130", null ],
      [ "Media and publication size", "md_docs_2development_2website.html#autotoc_md131", null ]
    ] ],
    [ "Controls", "md_docs_2user_2controls.html", [
      [ "Anywhere in the game", "md_docs_2user_2controls.html#autotoc_md133", null ],
      [ "Main menu and club choice", "md_docs_2user_2controls.html#autotoc_md134", null ],
      [ "Management screens", "md_docs_2user_2controls.html#autotoc_md135", [
        [ "Back and Forward", "md_docs_2user_2controls.html#autotoc_md136", null ],
        [ "Sidebar hubs", "md_docs_2user_2controls.html#autotoc_md137", null ],
        [ "Mouse on management screens", "md_docs_2user_2controls.html#autotoc_md138", null ]
      ] ],
      [ "Match day", "md_docs_2user_2controls.html#autotoc_md139", [
        [ "Playback", "md_docs_2user_2controls.html#autotoc_md140", null ],
        [ "Substitutions board and tactics", "md_docs_2user_2controls.html#autotoc_md141", null ],
        [ "Touchline shouts", "md_docs_2user_2controls.html#autotoc_md142", null ],
        [ "3D cameras", "md_docs_2user_2controls.html#autotoc_md143", null ],
        [ "Mouse in the match view", "md_docs_2user_2controls.html#autotoc_md144", null ],
        [ "Play mode", "md_docs_2user_2controls.html#autotoc_md145", null ]
      ] ],
      [ "Where your files are", "md_docs_2user_2controls.html#autotoc_md146", null ]
    ] ],
    [ "Saves, settings and troubleshooting", "md_docs_2user_2files-and-troubleshooting.html", [
      [ "Recover a save", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md148", null ],
      [ "Report a problem", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md149", null ],
      [ "Use an isolated test career", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md150", null ],
      [ "Player12 and earlier careers", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md151", null ]
    ] ],
    [ "Getting started", "md_docs_2user_2getting-started.html", [
      [ "1. Start a career", "md_docs_2user_2getting-started.html#autotoc_md153", null ],
      [ "2. Your first day", "md_docs_2user_2getting-started.html#autotoc_md154", null ],
      [ "3. Get to know the squad", "md_docs_2user_2getting-started.html#autotoc_md155", null ],
      [ "4. Lineup and tactics", "md_docs_2user_2getting-started.html#autotoc_md156", null ],
      [ "5. Training and staff", "md_docs_2user_2getting-started.html#autotoc_md157", null ],
      [ "6. Scouting and transfers", "md_docs_2user_2getting-started.html#autotoc_md158", null ],
      [ "7. The youth academy", "md_docs_2user_2getting-started.html#autotoc_md159", null ],
      [ "8. Advancing the calendar", "md_docs_2user_2getting-started.html#autotoc_md160", null ],
      [ "9. Match day", "md_docs_2user_2getting-started.html#autotoc_md161", [
        [ "3D camera controls", "md_docs_2user_2getting-started.html#autotoc_md162", null ]
      ] ],
      [ "10. Beyond the first season", "md_docs_2user_2getting-started.html#autotoc_md163", null ],
      [ "Tips", "md_docs_2user_2getting-started.html#autotoc_md164", null ]
    ] ],
    [ "In-game editor", "md_docs_2user_2in-game-editor.html", null ],
    [ "Install and run", "md_docs_2user_2installation.html", [
      [ "Download and play", "md_docs_2user_2installation.html#autotoc_md167", null ],
      [ "Build from source", "md_docs_2user_2installation.html#autotoc_md168", [
        [ "Linux", "md_docs_2user_2installation.html#autotoc_md169", null ],
        [ "macOS", "md_docs_2user_2installation.html#autotoc_md170", null ],
        [ "Windows", "md_docs_2user_2installation.html#autotoc_md171", null ],
        [ "Other build options", "md_docs_2user_2installation.html#autotoc_md172", null ]
      ] ],
      [ "Running", "md_docs_2user_2installation.html#autotoc_md173", null ]
    ] ],
    [ "Worlds: play, build and share", "md_docs_2user_2world-editor.html", [
      [ "Start a career in another world", "md_docs_2user_2world-editor.html#autotoc_md175", null ],
      [ "Build a world", "md_docs_2user_2world-editor.html#autotoc_md176", null ],
      [ "Problems", "md_docs_2user_2world-editor.html#autotoc_md177", null ],
      [ "Combine worlds", "md_docs_2user_2world-editor.html#autotoc_md178", null ],
      [ "Save and share", "md_docs_2user_2world-editor.html#autotoc_md179", null ]
    ] ],
    [ "Feature tour", "md_docs_2project_2features.html", [
      [ "Screenshots", "md_docs_2project_2features.html#autotoc_md181", null ]
    ] ],
    [ "Roadmap", "md_docs_2project_2roadmap.html", [
      [ "Start from what already works", "md_docs_2project_2roadmap.html#autotoc_md183", null ],
      [ "First priority: make existing decisions easier", "md_docs_2project_2roadmap.html#autotoc_md184", null ],
      [ "Release confidence and football quality", "md_docs_2project_2roadmap.html#autotoc_md185", null ],
      [ "In-game editing: safe changes before arbitrary worlds", "md_docs_2project_2roadmap.html#autotoc_md186", [
        [ "1. Edit supported data for a new career", "md_docs_2project_2roadmap.html#autotoc_md187", null ],
        [ "2. Make creations shareable and recoverable", "md_docs_2project_2roadmap.html#autotoc_md188", null ],
        [ "3. Separate countries from today's league-pyramid convention", "md_docs_2project_2roadmap.html#autotoc_md189", null ],
        [ "4. Expose competition rules, then expand supported formats", "md_docs_2project_2roadmap.html#autotoc_md190", null ]
      ] ],
      [ "Friendlies, invitations and summer competitions", "md_docs_2project_2roadmap.html#autotoc_md191", null ],
      [ "Community building: people and ownership", "md_docs_2project_2roadmap.html#autotoc_md192", null ],
      [ "Turn the roadmap into a contribution", "md_docs_2project_2roadmap.html#autotoc_md193", null ]
    ] ],
    [ "Add yourself as a player", "md_docs_2contributing_2player-cameo.html", [
      [ "1. Add the player in the World editor", "md_docs_2contributing_2player-cameo.html#autotoc_md195", null ],
      [ "2. Or add one line by hand", "md_docs_2contributing_2player-cameo.html#autotoc_md196", null ],
      [ "3. Check it in a new career", "md_docs_2contributing_2player-cameo.html#autotoc_md197", null ],
      [ "4. Include it in your contribution", "md_docs_2contributing_2player-cameo.html#autotoc_md198", null ]
    ] ],
    [ "Namespaces", "namespaces.html", [
      [ "Namespace List", "namespaces.html", "namespaces_dup" ],
      [ "Namespace Members", "namespacemembers.html", [
        [ "All", "namespacemembers.html", "namespacemembers_dup" ],
        [ "Functions", "namespacemembers_func.html", "namespacemembers_func" ],
        [ "Variables", "namespacemembers_vars.html", "namespacemembers_vars" ],
        [ "Typedefs", "namespacemembers_type.html", null ],
        [ "Enumerations", "namespacemembers_enum.html", null ],
        [ "Enumerator", "namespacemembers_eval.html", null ]
      ] ]
    ] ],
    [ "Concepts", "concepts.html", "concepts" ],
    [ "Classes", "annotated.html", [
      [ "Class List", "annotated.html", "annotated_dup" ],
      [ "Class Index", "classes.html", null ],
      [ "Class Hierarchy", "hierarchy.html", "hierarchy" ],
      [ "Class Members", "functions.html", [
        [ "All", "functions.html", "functions_dup" ],
        [ "Functions", "functions_func.html", "functions_func" ],
        [ "Variables", "functions_vars.html", "functions_vars" ],
        [ "Typedefs", "functions_type.html", null ],
        [ "Enumerations", "functions_enum.html", null ],
        [ "Enumerator", "functions_eval.html", null ],
        [ "Related Symbols", "functions_rela.html", null ]
      ] ]
    ] ],
    [ "Files", "files.html", [
      [ "File List", "files.html", "files_dup" ],
      [ "File Members", "globals.html", [
        [ "All", "globals.html", "globals_dup" ],
        [ "Functions", "globals_func.html", "globals_func" ],
        [ "Variables", "globals_vars.html", "globals_vars" ],
        [ "Typedefs", "globals_type.html", null ],
        [ "Enumerations", "globals_enum.html", "globals_enum" ],
        [ "Enumerator", "globals_eval.html", null ],
        [ "Macros", "globals_defs.html", null ]
      ] ]
    ] ]
  ] ]
];

var NAVTREEINDEX =
[
"SQLLoader_8cpp.html",
"board__requests_8h.html#aa1ad4d9663c9ee7d505cdbd9cf0d005aa4905ac9d6a22bdfc1ae096094ce6248d",
"classAudio_1_1CrowdBed.html#a592476989ede2580e82596db47ec1db5",
"classAwardSystem.html#a8d48ad27cee82b170990de5a40208c9f",
"classCalendar.html#a40276008c6e09e0c35c3a0d5d66d8c5c",
"classContinentalCompetitions.html#ae78880cee4192914f04799b69f119245",
"classDrawCeremonyDialog.html#a92345dc724baeebc896befb685483b00",
"classFileDialog.html#a222e21de3c8311871c1339f2040920dc",
"classGame.html#abb23a7165d9a303f6c646448af3a1a29",
"classGameController.html#a6faf0112a05e29047b892977789baf69",
"classGameController.html#af48b9c249da4136df4e08434bf6db905",
"classGameXgSweep.html#aa200918c742ecd94caf07822eebae3be",
"classInput_1_1ActionRegistry.html#af63844be7f48f25374ca1f475fd52f20",
"classLogger.html#a52d98131462d3254f76fae8f43b2fa90",
"classManagerCareer.html#a715b10b3dee4514f4c94f9619f857674",
"classMatchAudio.html#a431db5102061618799c0902342f99d20",
"classMatchEngine.html#a230935b41a936aa521ade7315c48722b",
"classMatchEngine.html#a5a71e0ccc74c44c7c0228e84987745d5",
"classMatchEngine.html#a8d34c60bb5f118d439b0bffcec014263",
"classMatchEngine.html#ace6a467f04e391a3a5cd50a1fe8a4eee",
"classMatchInsightsView.html#af70851c82f5c5d3e1b6b40e55b6d8532",
"classMatchScene.html#a01f40ee28ced5e0c9e933f26ea528bf7",
"classMatchTracker.html#a2f5802155e287bc77ff4192cca49b11e",
"classNavHistory.html#aa21259f918645251c7d9d7e73fbf500a",
"classPlayerProfileScene.html#a38c8a429d4599000281d9859834f925a",
"classReservesScene.html#a37f454683f2f0588a87a90ea33857d86",
"classSandboxRecorder.html#af4c2f1bb8738778bbf019266da06c020",
"classScoutingSystem.html#a6f8efb3832f36e707c5bb15dfa1d454c",
"classShotMapScene.html#a37fe3fa6c1e7e32da060a518676be54f",
"classStaffScene.html#a98736819ce152928017650f5a2a38347",
"classTeamRepository.html#abbf294404e30d0926d530880365103e3",
"classTrainingScene.html#a8d052680d419a46782f3b20c59d67b0d",
"classTransferMarketScene.html#a866ab41d4561d2e20f63a09cf76ee3bcacb5546d02b9407e7dfcc426c9f619a1c",
"classWorldChoiceDialog.html#a86f3c765fb4f5696264eeaac8338efdaa922bd32f50386efc130e4606c1f1b833",
"classWorld_1_1PerWorld.html#a94d46d69bfafd810712f62db1d4e268b",
"classZoneSessionScene.html#a4f874697b7cca4c92d60e5fb277c9f81",
"delegation_8h.html#a0eacc1250f4a2bce7ad69f0e0677202f",
"functions_vars_z.html",
"holiday_8h.html#aa783318145e94416e7dc29ed5f8c1889",
"interactions_8cpp.html#ad31a24ee08092fcfe6f387ecf4a507f0",
"languages_8h.html#a15be38758ec16bd1229f53bd53c7084d",
"main__game__scene_8cpp.html",
"match__ball__physics_8h.html",
"match__body__shape__binturong_8h.html#aadf786602e8dc7efe8a71a4a9573928a",
"match__brain__capybara__members_8h.html#a952bbba3a8b20671f342d98b5019e193",
"match__derived__stats_8h.html#a64343db498eb20ecb263819930bef09bacc65dd7b535ac7fc2363aeb572cc2a8e",
"match__events_8h.html#a6af6e0b936779ad5be26463896f0e5fda007a3c4175ca4f86d9dc49e4f2e9cf8a",
"match__layout_8h.html#a97846d39cff8bed68b5c476a85292e82a1a6536af4d54ddadc8239ec51aa1f81e",
"match__possession_8h.html#ab6201f5c903b3901ca43081d4cf1171da7a21a7db2b47abdc4497bab646e35a76",
"match__rules_8h.html#ae7983b61d36633239997f04bebd1a56d",
"match__sandbox__session_8h.html#aab3e5ec9403529161cff06aeaca64e33",
"match__stadium__3d_8h.html#a4a95d806375a3b288ef98efb0a6ce53e",
"md_docs_2development_2match-engine.html#autotoc_md60",
"namespaceAwards.html#a5f570d20148efe9b9b5002194a81b808",
"namespaceCompetitions.html#ad140b2e9cf02cf142ac79faa17cc3911",
"namespaceInput_1_1Ids.html#a398fdacc837777b0e0e672a8e319a28c",
"namespaceManagerMarketModel.html#acac26de366e02fc1d25fc48899ae6695",
"namespaceNavigation.html#a6bd7d087893d02da142225bd19b4e27b",
"namespaceRenderMath.html#a097db1c2e8fa7522414036d62b4faf35",
"namespaceSquadPlanner.html#a7fcf240f2907e3e526379384418cb901",
"namespaceTheme.html#aa14c29b77c9ac5f72844970ad79a0eef",
"namespaceUI.html#a4e3e02023e3c9d99f68862819df6b608a156253748c473e922440d93397271317",
"namespaceYouthModel.html#a3949eb060d9e7530a794f34fdff4e20b",
"nav__history_8h.html#a0b03b54aa57b04c56e6486b1dcaa875dafee1f202df8193b3ba65f00ad61efcef",
"player__habits_8h.html#a3f1fcf6b83e171522862ec0dd625449e",
"runtime__editor_8cpp.html#a99a5437172bf91a9e7b34994a92381e9",
"season__agenda_8cpp.html",
"staff__careers_8cpp.html#a130e0b002e6e01c2c9122e6275ed4c59",
"structAnalysisLine.html#ab5df5fd68a1ea8c51620e406e0d49e9e",
"structBoardRequestRecord.html#a30ec7549ecf266c0b5143491e4a2e4b0",
"structBrainFlow_1_1OffBallRecord_1_1CommitCall.html#a69f0511b9d0c69b97d11fceed6ba6dc9",
"structClubPlayerTotal.html#a6a36004f38dd9b5469013d906e22a801",
"structContactProfile.html#adba2c161d604fd2f4b796b457ccc08cf",
"structDataHubScene_1_1LeaderRow.html#af139d6e991371cc21891e5161b6c1bd8",
"structEditorField.html#afc3a09a87d815a5d3503170dda5200f6",
"structGameController_1_1ReserveOverview.html#a47a1e49d4ebc64857576286861dd9540",
"structHeldTackleCapybara.html#a042982f42f5a0c63a346e22327a825ba",
"structInternationalScene_1_1EntrantLine.html#a5d4647fe6fb0972b837e0bb746891640",
"structLab_1_1Estimate.html",
"structLab_1_1MatchSample.html#a479bac210cd5ac354ba60b7ffcf0bc94",
"structLab_1_1MatchSample.html#ab94a1237f29de36a129c7be07bbf81a8",
"structLab_1_1SeasonVitals.html#aadc94b51fafa6f29317a3e94fceb9e58",
"structLoanNegotiation_1_1BorrowerReply.html",
"structManagerStint.html#a3ba24974a568b2077f60a458ca27fdfa",
"structMatchDecisionDetail.html#a4e62d04e239cd5d9b9b3f89a0d18365f",
"structMatchEngine_1_1HeaderPlay.html#ae173ec5750ddfe84a76520cb4de1e744a74865791b8c9c22c7ce83d0c366a6a07",
"structMatchGround_1_1Layout.html#a40b0f4f083995f22605b6cfa95cde9db",
"structMatchPlayer.html#afea585b4992714fe84b8b459accbcc66",
"structMatchRender3DTuning_1_1Boards.html#a87671ffe85fc7f18cfd2b577391034c3",
"structMatchRender3DTuning_1_1Grass.html#a179590d9556bee06cb941b5109f139cf",
"structMatchRender3DTuning_1_1Ripple.html#af9db4fdc39fde1572397169ecedae61d",
"structMatchRenderer2D_1_1State.html#a3b87780c679ab1eebec8698419e34b14",
"structMatchReportEvent.html#a2a9cab4b991cc9448939ff5a99a84462",
"structMatchSceneTuning_1_1Stadium.html#aa5e41360971204d874fd9802fbcb02e3",
"structMatchStats.html#a9ee1c20d0f9c5a3eaba6ba56ae1093d6",
"structMatchTuning_1_1Ball.html#ab0ffe9285716cbb921816daae095de58",
"structMatchTuning_1_1Defending.html#a6240be1db973a7b5d50bcef3ceb38729",
"structMatchTuning_1_1Goalkeeper.html#a668d7b66d6d5e961c040f6841693c672",
"structMatchTuning_1_1Passing.html#ae14b2ecd49fb6affb64b99a0d4bae3ec",
"structMatchTuning_1_1Shape.html#a15ad68189063f0751b11e31ddebc03b2",
"structMatchTuning_1_1Strike.html#a32a30134c34c8817f8b786c6fdaa5321",
"structMatchTuning_1_1Touchline.html#adf2e823df36a5663d9fb7475b14367ef",
"structNationalJobOffer.html#a46e7a1e981dfbaf7bc18b305b12151db",
"structOppositionPlayer.html#a197fb96aef5e48002bf7da3d837ec362",
"structPlayerDynamics.html#a3782bd3518fa7abc5ad4d0c8dce91c69",
"structPlayerRig_1_1KickTiming.html#aaf271fc4eaded5afef67a602a14b58e9",
"structPossessionSnapshot.html#a6e1678ca79bb5eaed2f23f3337fe3d48",
"structRenderMath_1_1Projection.html",
"structSandboxPageUI_1_1Style.html#a9b0282b76a1b8d65cd2c7a293651cdbe",
"structScoutingScene_1_1PlayerLine.html",
"structShotHands.html#a1c00ae5c7a221c1b4acde48832832672",
"structStadium3D_1_1CrowdDot.html#a24cc22d58f378d09c08badda14ace7e6",
"structStandingsScene_1_1ScorerRow.html#a648217dba4924588da8bf0f078ba6958",
"structTeamMatchStats.html#abafa36cfd5bf5b289ee6a77297edbb77",
"structTrackedShot.html#a6b8104074620db73f98106bc6d38c518",
"structTransferMarketScene_1_1TargetRow.html#ad711d0127eca665da7084bbd7270392d",
"structTransferObligation.html#ac7db76e4995d95e2b8e6c14758b158bc",
"structTransferTuning_1_1Valuation.html#a79d77c88eb2a67442e5fe80fe0a90d31",
"structWalkState.html#a493b89d8fbe2a07ef1b5f99457c74999",
"structWorldTuning_1_1Fitness.html#a0c4c8786d806bb08038e8d88d375b015",
"structWorld_1_1Region.html#a80bfb98eaa85b2e9b48c8e6707dc5d7e",
"tactics_8cpp.html#ac6e7d9bb3ad5a38133b46dada8fcd586",
"training_8h.html",
"transfer__negotiation_8h.html#ae57dd911ea66a593cdaf297aed3eaa68a6adf97f83acf6453d4a6a4b1070f3754",
"world__combine_8cpp.html#ad4f6a38e725118afcde5fbb91ccbbb12",
"world__rng_8h.html#af5e816077f23ffdc96f59daac1d04b7e"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';