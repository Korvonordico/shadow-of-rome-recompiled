#pragma once
// First-run wizard inside the existing game window. No installer process.
namespace sor::install {
enum class Screen { ChooseISO, ChooseFolder, Copy, Verify, Play, Repair };
enum class Event { ValidISO, FolderConfirmed, CopyComplete, VerifiedAndCommitted, Failed, Cancel, Retry };
// Startup checks installed data only; never use an old ISO path as fallback.
constexpr Screen start(bool hasRecord, bool intact) {
    return !hasRecord ? Screen::ChooseISO : intact ? Screen::Play : Screen::Repair;
}
// Copy to a fresh staging directory. Never touch saves, mods or the source.
// Only the installer may signal VerifiedAndCommitted after publishing the record.
constexpr Screen next(Screen s, Event e) {
    if (s == Screen::Play) return s;
    if (e == Event::Cancel) return Screen::ChooseISO;
    if (e == Event::Failed) return Screen::Repair;
    if (s == Screen::Repair && e == Event::Retry) return Screen::ChooseISO;
    if (s == Screen::ChooseISO && e == Event::ValidISO) return Screen::ChooseFolder;
    if (s == Screen::ChooseFolder && e == Event::FolderConfirmed) return Screen::Copy;
    if (s == Screen::Copy && e == Event::CopyComplete) return Screen::Verify;
    if (s == Screen::Verify && e == Event::VerifiedAndCommitted) return Screen::Play;
    return s;
}
}
