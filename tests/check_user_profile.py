#!/usr/bin/env python3
"""Static regression checks for the optional local user profile."""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
cpp = (root / "src/assistantpopup.cpp").read_text(encoding="utf-8")
header = (root / "src/assistantpopup.h").read_text(encoding="utf-8")
checks = {
    "profile has its own workspace navigation button with a uniform icon":
        'QStringLiteral("Profile")' in cpp and 'QStringLiteral("user-identity")' in cpp
        and "navigationIconSize(16, 16)" in cpp and "toggleProfilePage" in cpp,
    "profile page is registered in the main page stack":
        "pageStack_->addWidget(profilePage_)" in cpp,
    "profile offers name and an opt-in birthday":
        'QStringLiteral("Your name")' in cpp and 'QStringLiteral("Include birthday")' in cpp,
    "profile offers a short about-me note":
        'QStringLiteral("About me")' in cpp and 'userProfile/about' in cpp,
    "profile offers system setup notes":
        'QStringLiteral("Extra system notes")' in cpp and 'userProfile/systemNotes' in cpp,
    "basic environment details are detected automatically":
        "QSysInfo::prettyProductName()" in cpp and "QSysInfo::currentCpuArchitecture()" in cpp
        and 'XDG_CURRENT_DESKTOP' in cpp and 'XDG_SESSION_TYPE' in cpp,
    "profile values are saved in local application settings":
        all(key in cpp for key in ("userProfile/name", "userProfile/birthday", "userProfile/about", "userProfile/systemNotes")),
    "birthday is only shared when explicitly enabled":
        "profileBirthdayEnabledCheckBox_->isChecked()" in cpp
        and 'settings.remove(QStringLiteral("userProfile/birthday"))' in cpp,
    "profile context is included in Gemma chat system prompt":
        "QString lamerChatSystemPrompt()" in cpp and "USER PROFILE" in cpp and "QSettings settings;" in cpp,
    "profile values are bounded before entering context":
        "about.left(1200)" in cpp and "systemNotes.left(1200)" in cpp,
    "saving profile refreshes context counter":
        "updateContextCounter();" in cpp and "contextCountTimer_.start();" in cpp,
    "profile navigation state is reset on other pages":
        cpp.count("if (profileButton_) profileButton_->setObjectName(QStringLiteral(\"nav\"));") >= 4,
    "profile widgets and handlers are declared":
        "void saveUserProfile();" in header and "QDateEdit *profileBirthdayEdit_" in header
        and "QCheckBox *profileBirthdayEnabledCheckBox_" in header,
    "profile starts blank rather than prefilled with personal details":
        'settings.setValue(QStringLiteral("userProfile/name")' not in cpp[:cpp.find("void AssistantPopup::saveUserProfile")],
}
for label, passed in checks.items():
    if not passed:
        raise SystemExit(f"FAIL: {label}")
    print(f"PASS: {label}")
print("All user-profile regression checks passed.")
