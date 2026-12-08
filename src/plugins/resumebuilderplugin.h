#pragma once

#include <QString>

// User-provided resume facts and presentation preferences. Empty fields are
// intentionally omitted from the model request rather than guessed.
struct ResumeBuilderInput
{
    QString fullName;
    QString targetRole;
    QString targetCompany;
    QString email;
    QString phone;
    QString location;
    QString linkedIn;
    QString portfolio;
    QString professionalSummary;
    QString workExperience;
    QString education;
    QString skills;
    QString certifications;
    QString projects;
    QString volunteerLeadership;
    QString awardsLanguages;
    QString targetJobDescription;
    QString additionalInstructions;
    QString resumeFocus;
    QString formatStyle;
    QString lengthPreference;
    QString tone;
    bool optimizeForAts = true;
    bool includeCoverLetter = false;
};

class ResumeBuilderPlugin final
{
public:
    static QString systemPrompt();
    static QString buildUserPrompt(const ResumeBuilderInput &input,
                                   QString *validationError = nullptr);
};
