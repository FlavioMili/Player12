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
      [ "Fast builds", "md_docs_2development_2builds.html#autotoc_md36", null ],
      [ "Presets", "md_docs_2development_2builds.html#autotoc_md37", null ],
      [ "clang-tidy", "md_docs_2development_2builds.html#autotoc_md38", null ],
      [ "Dependency updates", "md_docs_2development_2builds.html#autotoc_md39", null ]
    ] ],
    [ "Design notes recovered from Spec Kitty", "md_docs_2development_2design-notes.html", [
      [ "Source provenance", "md_docs_2development_2design-notes.html#autotoc_md41", null ],
      [ "Rationale that still applies", "md_docs_2development_2design-notes.html#autotoc_md42", null ],
      [ "Planned contracts versus current implementation", "md_docs_2development_2design-notes.html#autotoc_md43", null ],
      [ "This documentation and extension pass", "md_docs_2development_2design-notes.html#autotoc_md44", null ]
    ] ],
    [ "Extending and modding", "md_docs_2development_2extending-and-modding.html", [
      [ "Edit data without rebuilding", "md_docs_2development_2extending-and-modding.html#autotoc_md46", null ],
      [ "Per-match settings for C++ tools", "md_docs_2development_2extending-and-modding.html#autotoc_md47", null ],
      [ "Choose the smallest behavior extension", "md_docs_2development_2extending-and-modding.html#autotoc_md48", null ],
      [ "Validate a behavior change", "md_docs_2development_2extending-and-modding.html#autotoc_md49", null ]
    ] ],
    [ "Match engine: implementation and rationale", "md_docs_2development_2match-engine.html", [
      [ "Ownership and data flow", "md_docs_2development_2match-engine.html#autotoc_md51", null ],
      [ "Coordinates and clocks", "md_docs_2development_2match-engine.html#autotoc_md52", null ],
      [ "One authoritative simulation step", "md_docs_2development_2match-engine.html#autotoc_md53", [
        [ "Round the pitch", "md_docs_2development_2match-engine.html#autotoc_md54", null ],
        [ "Training pitches", "md_docs_2development_2match-engine.html#autotoc_md55", null ],
        [ "Training sessions", "md_docs_2development_2match-engine.html#autotoc_md56", null ]
      ] ],
      [ "Choosing an advance API", "md_docs_2development_2match-engine.html#autotoc_md57", null ],
      [ "Ball flight, contacts and rules", "md_docs_2development_2match-engine.html#autotoc_md58", [
        [ "Calibrating finishing without changing keeper reach", "md_docs_2development_2match-engine.html#autotoc_md59", null ]
      ] ],
      [ "Determinism, replay and observation", "md_docs_2development_2match-engine.html#autotoc_md60", null ],
      [ "Implementation map and checks", "md_docs_2development_2match-engine.html#autotoc_md61", null ]
    ] ],
    [ "Player behavior: from attributes to actions", "md_docs_2development_2player-behavior.html", [
      [ "Persistent player versus match slot", "md_docs_2development_2player-behavior.html#autotoc_md63", [
        [ "Habits and taught positions", "md_docs_2development_2player-behavior.html#autotoc_md64", null ]
      ] ],
      [ "Behavior between matches", "md_docs_2development_2player-behavior.html#autotoc_md65", null ],
      [ "Team phase and coordinated assignments", "md_docs_2development_2player-behavior.html#autotoc_md66", null ],
      [ "Shape, roles and duties", "md_docs_2development_2player-behavior.html#autotoc_md67", null ],
      [ "Off-ball intentions and physical movement", "md_docs_2development_2player-behavior.html#autotoc_md68", null ],
      [ "On-ball choice and execution", "md_docs_2development_2player-behavior.html#autotoc_md69", null ],
      [ "Defending, keepers and external control", "md_docs_2development_2player-behavior.html#autotoc_md70", null ],
      [ "Reproducing a suspicious decision", "md_docs_2development_2player-behavior.html#autotoc_md71", null ]
    ] ],
    [ "Possession migration close-out", "md_docs_2development_2possession-validation.html", [
      [ "Evidence and reproduction", "md_docs_2development_2possession-validation.html#autotoc_md73", null ],
      [ "Scenario coverage", "md_docs_2development_2possession-validation.html#autotoc_md74", null ],
      [ "Ownership and compatibility audit", "md_docs_2development_2possession-validation.html#autotoc_md75", null ],
      [ "Remaining acceptance and follow-ups", "md_docs_2development_2possession-validation.html#autotoc_md76", null ]
    ] ],
    [ "Possession architecture", "md_docs_2development_2possession.html", [
      [ "Storage and mutation ownership", "md_docs_2development_2possession.html#autotoc_md78", null ],
      [ "Read queries and compatibility meanings", "md_docs_2development_2possession.html#autotoc_md79", null ],
      [ "Foot-control policy", "md_docs_2development_2possession.html#autotoc_md80", [
        [ "Claim expiry", "md_docs_2development_2possession.html#autotoc_md81", null ]
      ] ],
      [ "Friendly collection and receiver preference", "md_docs_2development_2possession.html#autotoc_md82", null ],
      [ "Version selection and persistence", "md_docs_2development_2possession.html#autotoc_md83", null ],
      [ "Boundary checks and diagnostics", "md_docs_2development_2possession.html#autotoc_md84", null ]
    ] ],
    [ "Building and releasing desktop packages", "md_docs_2development_2release.html", [
      [ "Development builds for main commits", "md_docs_2development_2release.html#autotoc_md89", null ],
      [ "Cutting a release", "md_docs_2development_2release.html#autotoc_md90", null ],
      [ "What each job does", "md_docs_2development_2release.html#autotoc_md91", null ],
      [ "Package layout and runtime paths", "md_docs_2development_2release.html#autotoc_md92", [
        [ "Crash reports and save recovery", "md_docs_2development_2release.html#autotoc_md93", null ]
      ] ],
      [ "Building a package locally (Linux)", "md_docs_2development_2release.html#autotoc_md94", null ],
      [ "Known limitations", "md_docs_2development_2release.html#autotoc_md95", null ]
    ] ],
    [ "Runtime editor architecture", "md_docs_2development_2runtime-editor.html", [
      [ "Persistence", "md_docs_2development_2runtime-editor.html#autotoc_md97", null ],
      [ "Runtime replacement", "md_docs_2development_2runtime-editor.html#autotoc_md98", null ],
      [ "Preserving custom data", "md_docs_2development_2runtime-editor.html#autotoc_md99", null ],
      [ "Extending a page or feature", "md_docs_2development_2runtime-editor.html#autotoc_md100", null ],
      [ "Checks", "md_docs_2development_2runtime-editor.html#autotoc_md101", null ]
    ] ],
    [ "Sandbox activity and Tools pages", "md_docs_2development_2sandbox-activities.html", [
      [ "Validation", "md_docs_2development_2sandbox-activities.html#autotoc_md103", null ],
      [ "Matches", "md_docs_2development_2sandbox-activities.html#autotoc_md104", null ],
      [ "Running a drill", "md_docs_2development_2sandbox-activities.html#autotoc_md105", null ],
      [ "Scrollbars", "md_docs_2development_2sandbox-activities.html#autotoc_md106", null ],
      [ "True View", "md_docs_2development_2sandbox-activities.html#autotoc_md107", null ],
      [ "Technique Bench", "md_docs_2development_2sandbox-activities.html#autotoc_md108", null ],
      [ "Contact Difficulty", "md_docs_2development_2sandbox-activities.html#autotoc_md109", null ],
      [ "Live training sessions", "md_docs_2development_2sandbox-activities.html#autotoc_md110", null ],
      [ "Drill Measure", "md_docs_2development_2sandbox-activities.html#autotoc_md111", null ],
      [ "Shot Map", "md_docs_2development_2sandbox-activities.html#autotoc_md112", null ],
      [ "Embedded recordings and analysis", "md_docs_2development_2sandbox-activities.html#autotoc_md113", null ]
    ] ],
    [ "Shared Sandbox engine settings", "md_docs_2development_2sandbox-engine-settings.html", [
      [ "Validation", "md_docs_2development_2sandbox-engine-settings.html#autotoc_md115", null ]
    ] ],
    [ "Sandbox sidebar", "md_docs_2development_2sandbox-sidebar.html", null ],
    [ "Sandbox splash", "md_docs_2development_2sandbox-splash.html", [
      [ "Timing", "md_docs_2development_2sandbox-splash.html#autotoc_md118", null ],
      [ "Validation", "md_docs_2development_2sandbox-splash.html#autotoc_md119", null ]
    ] ],
    [ "Tests and tools", "md_docs_2development_2testing.html", [
      [ "Lanes, labels and shards", "md_docs_2development_2testing.html#autotoc_md121", null ],
      [ "Shared fixtures (<tt>test/support/test_worlds.h</tt>)", "md_docs_2development_2testing.html#autotoc_md122", null ],
      [ "Run one area first", "md_docs_2development_2testing.html#autotoc_md123", null ],
      [ "Balance lab", "md_docs_2development_2testing.html#autotoc_md124", null ],
      [ "Screenshots", "md_docs_2development_2testing.html#autotoc_md125", null ],
      [ "Performance benchmarks", "md_docs_2development_2testing.html#autotoc_md126", null ],
      [ "Historical calibration failures", "md_docs_2development_2testing.html#autotoc_md127", null ]
    ] ],
    [ "Website documentation rendering", "md_docs_2development_2website.html", [
      [ "Lists and code examples", "md_docs_2development_2website.html#autotoc_md129", null ],
      [ "Diagram sizing and themes", "md_docs_2development_2website.html#autotoc_md130", null ],
      [ "Rendering repair walkthrough", "md_docs_2development_2website.html#autotoc_md131", null ],
      [ "Media and publication size", "md_docs_2development_2website.html#autotoc_md132", null ]
    ] ],
    [ "Controls", "md_docs_2user_2controls.html", [
      [ "Anywhere in the game", "md_docs_2user_2controls.html#autotoc_md134", null ],
      [ "Main menu and club choice", "md_docs_2user_2controls.html#autotoc_md135", null ],
      [ "Management screens", "md_docs_2user_2controls.html#autotoc_md136", [
        [ "Back and Forward", "md_docs_2user_2controls.html#autotoc_md137", null ],
        [ "Sidebar hubs", "md_docs_2user_2controls.html#autotoc_md138", null ],
        [ "Mouse on management screens", "md_docs_2user_2controls.html#autotoc_md139", null ]
      ] ],
      [ "Match day", "md_docs_2user_2controls.html#autotoc_md140", [
        [ "Playback", "md_docs_2user_2controls.html#autotoc_md141", null ],
        [ "Substitutions board and tactics", "md_docs_2user_2controls.html#autotoc_md142", null ],
        [ "Touchline shouts", "md_docs_2user_2controls.html#autotoc_md143", null ],
        [ "3D cameras", "md_docs_2user_2controls.html#autotoc_md144", null ],
        [ "Mouse in the match view", "md_docs_2user_2controls.html#autotoc_md145", null ],
        [ "Play mode", "md_docs_2user_2controls.html#autotoc_md146", null ]
      ] ],
      [ "Where your files are", "md_docs_2user_2controls.html#autotoc_md147", null ]
    ] ],
    [ "Saves, settings and troubleshooting", "md_docs_2user_2files-and-troubleshooting.html", [
      [ "Recover a save", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md149", null ],
      [ "Report a problem", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md150", null ],
      [ "Use an isolated test career", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md151", null ],
      [ "Player12 and earlier careers", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md152", null ]
    ] ],
    [ "Getting started", "md_docs_2user_2getting-started.html", [
      [ "1. Start a career", "md_docs_2user_2getting-started.html#autotoc_md154", null ],
      [ "2. Your first day", "md_docs_2user_2getting-started.html#autotoc_md155", null ],
      [ "3. Get to know the squad", "md_docs_2user_2getting-started.html#autotoc_md156", null ],
      [ "4. Lineup and tactics", "md_docs_2user_2getting-started.html#autotoc_md157", null ],
      [ "5. Training and staff", "md_docs_2user_2getting-started.html#autotoc_md158", null ],
      [ "6. Scouting and transfers", "md_docs_2user_2getting-started.html#autotoc_md159", null ],
      [ "7. The youth academy", "md_docs_2user_2getting-started.html#autotoc_md160", null ],
      [ "8. Advancing the calendar", "md_docs_2user_2getting-started.html#autotoc_md161", null ],
      [ "9. Match day", "md_docs_2user_2getting-started.html#autotoc_md162", [
        [ "3D camera controls", "md_docs_2user_2getting-started.html#autotoc_md163", null ]
      ] ],
      [ "10. Beyond the first season", "md_docs_2user_2getting-started.html#autotoc_md164", null ],
      [ "Tips", "md_docs_2user_2getting-started.html#autotoc_md165", null ]
    ] ],
    [ "In-game editor", "md_docs_2user_2in-game-editor.html", null ],
    [ "Install and run", "md_docs_2user_2installation.html", [
      [ "Download and play", "md_docs_2user_2installation.html#autotoc_md168", null ],
      [ "Build from source", "md_docs_2user_2installation.html#autotoc_md169", [
        [ "Linux", "md_docs_2user_2installation.html#autotoc_md170", null ],
        [ "macOS", "md_docs_2user_2installation.html#autotoc_md171", null ],
        [ "Windows", "md_docs_2user_2installation.html#autotoc_md172", null ],
        [ "Other build options", "md_docs_2user_2installation.html#autotoc_md173", null ]
      ] ],
      [ "Running", "md_docs_2user_2installation.html#autotoc_md174", null ]
    ] ],
    [ "Worlds: play, build and share", "md_docs_2user_2world-editor.html", [
      [ "Start a career in another world", "md_docs_2user_2world-editor.html#autotoc_md176", null ],
      [ "Build a world", "md_docs_2user_2world-editor.html#autotoc_md177", null ],
      [ "Problems", "md_docs_2user_2world-editor.html#autotoc_md178", null ],
      [ "Combine worlds", "md_docs_2user_2world-editor.html#autotoc_md179", null ],
      [ "Save and share", "md_docs_2user_2world-editor.html#autotoc_md180", null ]
    ] ],
    [ "Feature tour", "md_docs_2project_2features.html", [
      [ "Screenshots", "md_docs_2project_2features.html#autotoc_md182", null ]
    ] ],
    [ "Roadmap", "md_docs_2project_2roadmap.html", [
      [ "Start from what already works", "md_docs_2project_2roadmap.html#autotoc_md184", null ],
      [ "First priority: make existing decisions easier", "md_docs_2project_2roadmap.html#autotoc_md185", null ],
      [ "Release confidence and football quality", "md_docs_2project_2roadmap.html#autotoc_md186", null ],
      [ "In-game editing: safe changes before arbitrary worlds", "md_docs_2project_2roadmap.html#autotoc_md187", [
        [ "1. Edit supported data for a new career", "md_docs_2project_2roadmap.html#autotoc_md188", null ],
        [ "2. Make creations shareable and recoverable", "md_docs_2project_2roadmap.html#autotoc_md189", null ],
        [ "3. Separate countries from today's league-pyramid convention", "md_docs_2project_2roadmap.html#autotoc_md190", null ],
        [ "4. Expose competition rules, then expand supported formats", "md_docs_2project_2roadmap.html#autotoc_md191", null ]
      ] ],
      [ "Friendlies, invitations and summer competitions", "md_docs_2project_2roadmap.html#autotoc_md192", null ],
      [ "Community building: people and ownership", "md_docs_2project_2roadmap.html#autotoc_md193", null ],
      [ "Turn the roadmap into a contribution", "md_docs_2project_2roadmap.html#autotoc_md194", null ]
    ] ],
    [ "Add yourself as a player", "md_docs_2contributing_2player-cameo.html", [
      [ "1. Add the player in the World editor", "md_docs_2contributing_2player-cameo.html#autotoc_md196", null ],
      [ "2. Or add one line by hand", "md_docs_2contributing_2player-cameo.html#autotoc_md197", null ],
      [ "3. Check it in a new career", "md_docs_2contributing_2player-cameo.html#autotoc_md198", null ],
      [ "4. Include it in your contribution", "md_docs_2contributing_2player-cameo.html#autotoc_md199", null ]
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
"classAudio_1_1CrowdBed.html#a569d4aafe63612bb7803308ddb4a09a8",
"classAwardSystem.html#a884a93f0bad571d7f150d7f72eea1063",
"classCalendar.html#a3e41345afc3cd622b0cecc0b55d1daa8",
"classContinentalCompetitions.html#ae54d746f6e443d58b87e23d871d980b1",
"classDrawCeremonyDialog.html#a76397468431ecc4e89a750195e446e12",
"classFileDialog.html",
"classGame.html#a9fdd45e94d247e941dccd163e5737472",
"classGameController.html#a67b6df6d228ff3857833f9bc7a7e8a2d",
"classGameController.html#aec68484fb21a63dbb1d18f4a1043c028",
"classGameXgSweep.html#a5eac0c00412fd4d44006ef90bfaea79b",
"classInput_1_1ActionRegistry.html#ac591bcc86157dfc33f07a5554cc3983c",
"classLineupScene.html#a8af217046da783a9477aaffd22a91479",
"classManagerCareer.html#a41b388a21ad4df4ece57099d2f86cb7e",
"classMatchAnalysisPanel.html#ad48f883bf884ae8bed2cb0bc775f9274",
"classMatchEngine.html#a1fcbc51f9232282a0a9f0eb76c74f92f",
"classMatchEngine.html#a56ae3f3ad05b4794fbf216da11e23935",
"classMatchEngine.html#a8964bbf8c979c64321898756013a5dc7",
"classMatchEngine.html#acb2c3ac3bb768ecbe7f501f181d95da4",
"classMatchInsightsView.html#a9703e46b7b02cb09344894ce271368b8",
"classMatchSandboxScene.html#ab69eb606ef82735ea4c8cacdb82d9a9a",
"classMatchTacticsPanel.html#a87b4a526b47e61dff9ec49a172271dae",
"classNationalTeams.html#af3121e887296d5126e1dcacb917e31d9",
"classPlayerCompareScene.html#ad85c9194a6847c13eab250c2dc3fb3b6",
"classRenderMath_1_1ShirtNumbers.html#a738bb52aef49affb87f4c6c21275541a",
"classSandboxRecorder.html#ace5bb26d47d71ab6572f2b0a7349babfa76b5247aa61e4622a8afa653a464c8ba",
"classScoutingSystem.html#a2d4fafeeab85faa281569032d469a591",
"classShotMap.html#a58279a0a9c4782ca83f0a7cd9d11f4bf",
"classStaffScene.html#a0f8e5701c6175c6b056c7ade3191c940",
"classTeam.html#aaf363d95ada042958e1d984c0860f44f",
"classTrainingRegistry.html#afb6473780ec7051dd6aed48f459714ee",
"classTransferMarketScene.html#a55d8c75e8f10a3e2929b95fa933c8bc8",
"classWelcomeTour.html#ab4ea3c7c075cd439c30cf42776273737",
"classWorld_1_1Document.html#acc537f36e0ee0901dfbecf0587a0ef19",
"classZoneReplayScene.html#aeba82bd7e5a4a1877e01482eeb733064",
"data__hub_8h.html#aed8864a919c0fa90a647acdfcd0171a0af62fc486cd229d3ab9217f7f79811a3d",
"functions_vars_c.html",
"guidance_8h_source.html",
"input__actions_8h.html#afd3f3d3599f21485a784646b65047399",
"lab__stats_8h.html#a5df32b00701d83efe310cf329ea06e64",
"loan__negotiation_8h.html#a335a9bb17533ea37c418b45adde6a495aab6b5a70f211f3420bed4ff96b5921aa",
"match__analysis_8h.html#adc9ed6fee25f605c7f7a7a28992a07f1",
"match__body__binturong__members_8h.html#ae46b0d88de94cfd12b6238749197c075",
"match__brain__capybara__members_8h.html#a712bd156da70d88c413b51fb4272d107a04657bd15c63e7afb310c667ca274616",
"match__derived__stats_8h.html#a64343db498eb20ecb263819930bef09ba2ef4af639c4d1dc5ff51a2e1713f3fa7",
"match__engine__internal_8h.html#aa56bdf9fa1658b2521c9a19e417de33a",
"match__kit__colors_8cpp.html#af8c8c7395a66f175656e6ab39c9adb8d",
"match__possession_8h.html#ab6201f5c903b3901ca43081d4cf1171da4399faf91c11fdc6a5d3e8eeb4530e69",
"match__rules_8cpp.html#a796041a7ffd065604fbb186ba1aac27e",
"match__sandbox__scene_8h.html#a47bf431c33dde6bcbcee3ecb6b16a3cbad99c13b6a45258647976b3717c2fe3da",
"match__stadium__3d_8cpp.html#a550c4543a672bb0ed9d383e2e62f358f",
"md_docs_2contributing_2player-cameo.html#autotoc_md198",
"namespaceAudio.html#a53785f336966f33ae2815bc709373b02",
"namespaceCompetitionView.html",
"namespaceInput.html#a26f274c701761d6285fde4b9312b619ba6ac3227c311790fb4c3ebbe16920f93a",
"namespaceManagerContractModel.html#a87e749ed736648395a4c0f6e645ca771",
"namespaceMentoring.html#abd1a6d7f0d9fa81ea992778f42d4c009",
"namespacePossessionCoordination.html#aebbda77796e712728afe5abf93b99ba8",
"namespaceSkillTrainingSystem.html#a5b14a29b578b4df2ad21e7cbcc4efd13",
"namespaceTheme.html",
"namespaceUI.html#a07e5d0f4fba17e98cf98529aa537a8bf",
"namespaceWorldGeneration.html#adf3719d1d48d3071f8b0789c1aec9b43",
"nav__history_8h.html#a0b03b54aa57b04c56e6486b1dcaa875da30dfe6d17d4d5c2ea075423c30632b60",
"player__habits_8cpp.html#a38a342ed1f9026586737a2d60bd843c5",
"roles_8h.html#a25049a19fe6ffc37f4035732b370b42ca707354872d4e8210a2a573b99721b1fb",
"scouting_8h.html#afb6a9b99bbda0a8ffebebd5c5db9dced",
"staff_8h.html#aaf3b9bccf346227bd10192e418ddfe96a74c643bacfd4bda946ab07380bb088ce",
"structAiManager.html#ab2b56c3d00914b99bb74b46befd46a39",
"structBoardAnswerInputs.html#a85e1d4924d3d734c6d2e0d02980b3ce4",
"structBrainFlow_1_1OffBallRecord.html#ab48c8637da363e740b3f446d95a78ffe",
"structChartFrame.html#ac825f17932ff95af028a63a8eb03514a",
"structContactProfile.html#a3976a6a144eb38c3d0f00e3d806fd8db",
"structCrashReport_1_1Pending.html#aaab9cbb38bc5c609f6134df468a6b20a",
"structDropdownStyle.html#a93951e7da357c1f329cda57e38e6c52e",
"structGameController_1_1IncomingOfferView.html#afefc2992e8af78cb701758c81214dfb8",
"structHeadOfYouth.html",
"structInteractionState.html#a58ec80881522cd875070f1748fc64c95",
"structKeyMoment.html#a832d059da8bae85ac5f2dd3399dbdac7",
"structLab_1_1MatchSample.html#a36b0e8100a6345568559d6bbfe174393",
"structLab_1_1MatchSample.html#aaa41e3e6119ac1a6a334aead303574df",
"structLab_1_1SeasonVitals.html#a617c0c2e247ae5011263e986716fe99e",
"structLoanDeal.html#a7a8ba69949fc816bf371123dbc1859cf",
"structManagerScene_1_1VacancyRow.html#a55b90ed311aea5ff8f098fc69422c4e0",
"structMatchCommandRecord.html#a7b7576d0632b3bc7080d5d0364830820",
"structMatchEngine_1_1DrillRules.html#a5dce52fc2f0e2cb9dbaee16d7b8cc534",
"structMatchEngine_1_1Shootout.html#aa978a710024edd2faae2bba13b997f68",
"structMatchPlayer.html#a2fe103483c6296af93eeeeee78bfafb9",
"structMatchRender2DTuning_1_1Pressure.html#a3165280ea8696285f4b7e392a62b09ac",
"structMatchRender3DTuning_1_1Director.html#af603a820b23ef3ff1bc9f65526c31ca7",
"structMatchRender3DTuning_1_1Player.html#aa4d1b2a6c3bed434eb175519b4f2bd26",
"structMatchRenderPlayer.html#ad6781f805ba4027c7a77f0ae721ea609",
"structMatchRenderer3D_1_1State.html#a7e1ee8a786c2b3f7ecc1efc57844e02a",
"structMatchSceneTuning_1_1GoalFrame.html#afeb95c48afe350240a7e7bf831391568",
"structMatchStats.html#a44709c1868b892bff1fef856a89f6cc9",
"structMatchTuning_1_1Aerial.html#a37fbab967c97d7c4f47809a05cc5cd12",
"structMatchTuning_1_1DeadBall.html#acd92e4f9923d1f403e53988d266687ba",
"structMatchTuning_1_1Fatigue.html#a054f13f6cab051e61e548cd8db00b0c2",
"structMatchTuning_1_1Passing.html#a2587b4036b08ee93ac12b2edc408c823",
"structMatchTuning_1_1SetPiece.html#a0c2ebf31b2bbd83527bfba89012fb9d4",
"structMatchTuning_1_1Stoppage.html#aa48d6dd1a437af6379e1b35ba48e07e9",
"structMatchTuning_1_1Timing.html#a77aba8949c06e7244354e2481384c05f",
"structNameHash.html#ab814664af6b6784605f0d07c4443521d",
"structOfferNegotiationDialog_1_1Line.html",
"structPlayerAnalyticsRow.html#a3192d1d2df4c918d42ad7a8ed7a9a281",
"structPlayerRig_1_1FootState.html#a20e1d9b3d2df922c3ce20ee70bcc2218",
"structPossessionCoordination_1_1Candidate.html#a2c490fee8b57675c271a25a431614a28",
"structRegistrationOverview.html#ac306eab758f153e701b1dc4a2802079f",
"structRuntimeEditor_1_1Row.html#a6bf431626cc88f997bc5ea0fa66b6d88",
"structScoutedPlayerRow.html#ad89252bd2ea487404860266318c7ee6d",
"structSettings.html#ac1bec88f0653edaacf415f01a69ded08",
"structStadium3D_1_1AdBoard.html",
"structStaffScene_1_1PendingAction.html#a343b6bab4606e0f7bc8143f665289ab3adaa3b1e8f6a0603a00b4de70420b2844",
"structTalkOutcome.html#a6dd783375d650e7c3db6f86f72eec5f4",
"structTouchResult.html",
"structTransferMarketScene_1_1SquadRow.html#ad531b4fb7fa038c2ba059ad9583cac6f",
"structTransferNegotiation_1_1SquadFit.html#a517ec82cf1b42718711a401d58089737",
"structTransferTuning_1_1Negotiation.html#ad764e8dd866e48082543e6973c090e6a",
"structUI_1_1MoneyInputOptions.html#a04542b8834329ce5c33d5ffe561192e4",
"structWorldTuning_1_1Development.html#a7e24b00cb620420f9afba5c127505763",
"structWorld_1_1LoadResult.html",
"synth_8cpp.html#a53785f336966f33ae2815bc709373b02",
"training_8cpp.html#a09f486ad09f8eff66016ed8f7a0b343c",
"transfer__negotiation_8h.html#ac16348065bc0972cf21588fc7f36cd50a453e6aa38d87b28ccae545967c53004f",
"widgets_8h.html#abe84ad192094a2feb577188a6e978e50",
"world__rng_8h.html#a22972c380e4e8e5ebc7ec5b36c36542a",
"youth__academy_8h.html#a85d37a62590aec562187e1f8d678ad11"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';