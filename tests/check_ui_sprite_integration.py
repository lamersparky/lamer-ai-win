#!/usr/bin/env python3
"""Verify sprite artwork is packaged and wired into both LAMER-AI interfaces."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
qml = (ROOT / "src/plasmoid/main.qml").read_text(encoding="utf-8")
cpp = (ROOT / "src/assistantpopup.cpp").read_text(encoding="utf-8")
qrc = (ROOT / "resources/resources.qrc").read_text(encoding="utf-8")
cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
sprite_dir = ROOT / "resources/ui-sprites"

checks = {
    "sprite assets are present": (sprite_dir / "logo.png").is_file()
        and (sprite_dir / "icon-power.png").is_file()
        and (sprite_dir / "button-clear.png").is_file()
        and (sprite_dir / "button-send.png").is_file()
        and (sprite_dir / "icon-down-arrow.png").is_file()
        and (sprite_dir / "icon-up-arrow.png").is_file()
        and (sprite_dir / "brand-logo.png").is_file(),
    "Qt resource bundle includes the new logo and action icons": 'prefix="/ui-sprites"' in qrc
        and 'ui-sprites/brand-logo.png' in qrc and 'icon-nuke.svg' in qrc
        and 'icon-eject.svg' in qrc and 'ui-sprites/button-send.png' in qrc,
    "Plasma package copies sprite assets into contents/images": 'contents/images/ui-sprites/${sprite}' in cmake
        and 'foreach(sprite IN LISTS LAMER_AI_UI_SPRITES)' in cmake,
    "widget power state uses the compact power and eject graphics":
        '../images/ui-sprites/icon-power.png' in qml and '../images/icon-eject.svg' in qml,
    "widget chat controls use supplied action button graphics":
        'button-pause.png' in qml
        and 'button-resume.png' in qml and 'button-cancel.png' in qml
        and 'button-clear.png' in qml and 'button-send.png' in qml,
    "widget plus tools button remains its separate plus glyph":
        'id: toolsButton' in qml and 'text: "+"' in qml,
    "widget Clear and Send use exactly matching fixed dimensions":
        qml.count('Layout.preferredWidth: 76') >= 2
        and qml.count('Layout.preferredHeight: 50') >= 2
        and qml.count('Layout.maximumWidth: 76') >= 2
        and qml.count('Layout.maximumHeight: 50') >= 2,
    "desktop force-unload is an icon-only nuke action":
        ':/icons/icon-nuke.svg' in cpp and 'setAccessibleName(QStringLiteral("Force unload model"))' in cpp
        and 'QStringLiteral("Force unload")' not in cpp,
    "sidebar uses the generated transparent logo at the existing compact height":
        ':/ui-sprites/brand-logo.png' in cpp and 'setFixedSize(156, 42)' in cpp,
    "sidebar navigation glyphs share one 16px icon size without enlarging labels":
        'const QSize navigationIconSize(16, 16);' in cpp
        and cpp.count('setIconSize(navigationIconSize);') == 5,
    "window minimize control uses the supplied minimize sprite":
        ':/ui-sprites/button-minimize.png' in cpp and 'ui-sprites/button-minimize.png' in qrc,
    "power sprite is packaged and the obsolete skull sprite remains absent":
        'icon-power' in qrc + cmake and 'icon-skull' not in qrc + cmake,
    "model unload actions use the eject graphic in both interfaces":
        ':/icons/icon-eject.svg' in cpp and '../images/icon-eject.svg' in qml,
    "desktop clear and send controls use the matching button graphics":
        ':/ui-sprites/button-clear.png' in cpp and ':/ui-sprites/button-send.png' in cpp,
    "desktop automated workflows use pause, resume and stop graphics":
        ':/ui-sprites/button-pause.png' in cpp and ':/ui-sprites/button-resume.png' in cpp
        and ':/ui-sprites/button-stop.png' in cpp,
    "desktop plugin navigation uses a bundled puzzle icon":
        ':/icons/icon-plugins.svg' in cpp and 'icon-plugins.svg' in qrc,
    "desktop model action uses a compact power icon when unloaded":
        ':/ui-sprites/icon-power.png' in cpp and 'setFixedSize(42, 40)' in cpp,
    "desktop force-unload button matches the compact model power-control footprint":
        'forceUnloadButton_->setIconSize(QSize(30, 30));' in cpp
        and 'forceUnloadButton_->setFixedSize(42, 40);' in cpp
        and 'forceUnloadButton_->setIcon(QIcon(QStringLiteral(":/icons/icon-nuke.svg")))' in cpp,
    "desktop automation buttons use the same 84x54 footprint as the widget":
        'QSize(80, 50), QSize(84, 54)' in cpp
        and 'QSize(86, 58), QSize(92, 64)' not in cpp,
    "KJV and Will workflow actions use the widget's blue sprite-button language":
        ':/ui-sprites/button-apply.png' in cpp
        and cpp.count(':/ui-sprites/button-next.png') >= 2
        and cpp.count(':/ui-sprites/button-stop.png') >= 2,
    "plugin and tool path pickers use the same folder glyph as the studio":
        cpp.count(':/ui-sprites/icon-folder.png') >= 7,
    "settings, profile, and resume-save actions use the blue Save sprite":
        cpp.count(':/ui-sprites/button-save.png') >= 3,
    "desktop Tools control matches the widget's 30px circular plus button":
        'toolsButton_ = new QPushButton(QStringLiteral("+"), chatPage_);' in cpp
        and 'toolsButton_->setFixedSize(30, 30);' in cpp
        and 'border-radius:15px' in cpp,
    "desktop attachment control matches the model browser folder size":
        'setSpriteButton(browseButton' in cpp and 'setSpriteButton(attachFileButton_' in cpp
        and cpp.count('QSize(30, 30), QSize(42, 40)') >= 2,
    "desktop Clear and Send are adjacent and exactly the same size":
        cpp.count('QSize(70, 46), QSize(76, 50)') >= 2
        and cpp.index('bottomRow->addWidget(clearButton_);') < cpp.index('bottomRow->addWidget(sendButton_);')
        and cpp.index('bottomRow->addWidget(sendButton_);') - cpp.index('bottomRow->addWidget(clearButton_);') < 100,
    "desktop attachment controls use icon-only folder then close then filename":
        ':/ui-sprites/icon-folder.png' in cpp and ':/ui-sprites/button-close.png' in cpp
        and cpp.index('attachmentRow->addWidget(attachFileButton_);')
            < cpp.index('attachmentRow->addWidget(removeAttachmentButton_);')
        and cpp.index('attachmentRow->addWidget(removeAttachmentButton_);')
            < cpp.index('attachmentRow->addWidget(attachedFileLabel_, 1);'),
    "desktop chat includes the top and bottom scroll controls in its reserved rail":
        ':/ui-sprites/icon-up-arrow.png' in cpp
        and ':/ui-sprites/icon-down-arrow.png' in cpp
        and 'transcriptScrollColumn->setFixedWidth(28);' in cpp,
}
for label, passed in checks.items():
    if not passed:
        raise SystemExit(f"FAIL {label}")
    print(f"PASS {label}")
print("All UI sprite integration checks passed.")
