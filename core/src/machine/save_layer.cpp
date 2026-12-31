// SPDX-License-Identifier: AGPL-3.0-only
//
// The save-layer table, and the matcher that reads a path against it.
// save_layer.h has the reasoning; `docs/hosts.md` §6 has the runs the
// table was gathered from.

#include "amberfolio/machine/save_layer.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/launcher_view.h"
#include "amberfolio/machine/vfs.h"

namespace amberfolio::machine {
namespace {

/// The baseline edition's save layer, watched rather than guessed: the
/// load menu asks the save directory about `SAVGAM<S>.DAT` for `S` from
/// `A` to `J` and about `CHRDAT<S><N>.SAV` for `N` from 1 to 8, and a
/// save creates exactly the files below and no others.
///
/// Most specific pattern first — the three `<NAME>` rows are last
/// because each of them would otherwise match a member's record, and the
/// configuration file is ahead of them because on a copy that saves
/// beside its game files it is in the save directory too.
constexpr std::array<save_file, 12> baseline_files{{
    {.pattern = "SAVGAM<S>.DAT",
     .kind = save_file_kind::slot,
     .required = true,
     .about = "the saved game; the load menu learns which slots exist by "
              "opening this file for every letter in turn"},
    {.pattern = "CHRDAT<S><N>.SAV",
     .kind = save_file_kind::member,
     .required = true,
     .about = "one party member's record, written for every member of the "
              "party the save was taken from"},
    {.pattern = "CHRDAT<S><N>.ITM",
     .kind = save_file_kind::member,
     .required = false,
     .about = "what that member carries; a save that finds nothing to write "
              "deletes it rather than leaving an empty one"},
    {.pattern = "CHRDAT<S><N>.SPC",
     .kind = save_file_kind::member,
     .required = false,
     .about = "that member's memorized spells; absent for a member who casts "
              "none"},
    {.pattern = "CHARLIST.TXT",
     .kind = save_file_kind::roster,
     .required = false,
     .about = "the characters on the disk that are in no party; shared by "
              "every slot and written when one is made or taken up"},
    {.pattern = "AFMAP<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: what the automap had explored when slot <S> "
              "was written"},
    {.pattern = "AFSEEN<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: which journal entries the game had cited "
              "when slot <S> was written"},
    {.pattern = "AFMODE<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: whether that slot's party plays in story "
              "mode"},
    {.pattern = "POOL.CFG",
     .kind = save_file_kind::config,
     .required = false,
     .about = "the program's settings, read at boot and written only by the "
              "configuration program beside it: a game file, not a "
              "playthrough's",
     .anchor = save_file_anchor::current_directory},
    {.pattern = "<NAME>.CHA",
     .kind = save_file_kind::character,
     .required = false,
     .about = "a character kept under a name the player chose; a save moves "
              "the party's own into the slot and unlinks these"},
    {.pattern = "<NAME>.ITM",
     .kind = save_file_kind::character,
     .required = false,
     .about = "what that character carries"},
    {.pattern = "<NAME>.SPC",
     .kind = save_file_kind::character,
     .required = false,
     .about = "that character's memorized spells"},
}};

/// The baseline, Pool of Radiance: the first of the three editions this
/// build has a save layer for (`edition.h`), each named by its program
/// image the way a seam names one.
constexpr save_layer baseline{
    .fingerprint =
        "d825df2b174675c9088ba1489488bdeebe66ad2a22943f17d3a198e60b6a07bd",
    .slots = "ABCDEFGHIJ",
    .members = 8,
    .files = baseline_files,
};

/// Curse of the Azure Bonds' save layer (#554), watched the same way on
/// the Steam copy: a save to slot `C` from the camp menu writes
/// `SAVGAM<S>.DAT` and, per member, `CHRDAT<S><N>.SAV` and — for a member
/// under an effect — `CHRDAT<S><N>.FX`, opening each record first to see
/// whether it is there. What a member carries goes in `.SWG` and a
/// character kept under a name the player chose is `<NAME>.GUY`, the
/// party menu's ADD listing every `*.GUY`; those names are the program's
/// own (the overlay file spells them), and every row has been seen
/// written (`docs/hosts.md` §6, `docs/playable-curse.md`): `<NAME>.GUY`
/// and `<NAME>.FX` when a new character is kept, `CHRDAT<S><N>.SWG` when
/// a save is made by a party with a member who carries something. The
/// shipped parties carry nothing, so a save straight from one writes no
/// `.SWG`. The program keeps no roster file.
///
/// Most specific first, as above: the configuration file, then the three
/// `<NAME>` rows last.
constexpr std::array<save_file, 11> curse_files{{
    {.pattern = "SAVGAM<S>.DAT",
     .kind = save_file_kind::slot,
     .required = true,
     .about = "the saved game; the load menu lists the slots whose file is "
              "there"},
    {.pattern = "CHRDAT<S><N>.SAV",
     .kind = save_file_kind::member,
     .required = true,
     .about = "one party member's record, written for every member of the "
              "party the save was taken from"},
    {.pattern = "CHRDAT<S><N>.SWG",
     .kind = save_file_kind::member,
     .required = false,
     .about = "what that member carries; absent for a member who carries "
              "nothing"},
    {.pattern = "CHRDAT<S><N>.FX",
     .kind = save_file_kind::member,
     .required = false,
     .about = "the effects that member is under; absent for a member under "
              "none"},
    {.pattern = "AFMAP<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: what the automap had explored when slot <S> "
              "was written"},
    {.pattern = "AFSEEN<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: which journal entries the game had cited "
              "when slot <S> was written"},
    {.pattern = "AFMODE<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: whether that slot's party plays in story "
              "mode"},
    {.pattern = "CURSE.CFG",
     .kind = save_file_kind::config,
     .required = false,
     .about = "the program's settings, read at boot and written by the "
              "seller's launcher: a game file, not a playthrough's",
     .anchor = save_file_anchor::current_directory},
    {.pattern = "<NAME>.GUY",
     .kind = save_file_kind::character,
     .required = false,
     .about = "a character kept under a name the player chose; the party "
              "menu's ADD lists them"},
    {.pattern = "<NAME>.SWG",
     .kind = save_file_kind::character,
     .required = false,
     .about = "what that character carries"},
    {.pattern = "<NAME>.FX",
     .kind = save_file_kind::character,
     .required = false,
     .about = "the effects that character is under"},
}};

constexpr save_layer curse{
    .fingerprint =
        "42fcefd6785679568b00bc1fb5b1d81ac2773416be4a35e0363920ddf6b78acd",
    .slots = "ABCDEFGHIJ",
    .members = 8,
    .files = curse_files,
};

/// Secret of the Silver Blades' save layer (#606), as far as it has been
/// watched on the Steam copy: the load menu finds `SAVGAM<S>.DAT` for
/// `S` from `A` to `J`, and a save from the party menu creates
/// `SAVGAM<S>.DAT` and, per member, `CHRDAT<S><N>.SAV` and — for a member
/// under an effect — `CHRDAT<S><N>.SFX`, opening each record first to see
/// whether it is there and unlinking an effects file before writing it
/// again. The save prompt offers the ten letters. REMOVE CHARACTER FROM
/// PARTY keeps the member as `<NAME>.WHO`, with a `<NAME>.SFX` when the
/// member is under an effect. What a member carries is `.STF`: the
/// shipped parties carry nothing, and a save from the camp after one
/// member took two items from the opening's treasure wrote that member's
/// `CHRDAT<S><N>.STF`, and removing the member then wrote `<NAME>.STF`
/// (#608). The shipped parties have six members; a seventh and an eighth,
/// who joined in the story, were saved and loaded as other members,
/// `CHRDAT<S>7.SAV` and `CHRDAT<S>8.SAV`, each with its `.SFX` and `.STF`
/// (#667, #668), and eight is the bound, as in the first two games.
/// `AFMAP<S>.DAT` and `AFSEEN<S>.DAT` are this build's own, the automap's
/// exploration and the journal's read log (#609).
///
/// Most specific first, as above: the configuration file, anchored where
/// the program was started, then the three `<NAME>` rows last.
constexpr std::array<save_file, 12> secret_files{{
    {.pattern = "SAVGAM<S>.DAT",
     .kind = save_file_kind::slot,
     .required = true,
     .about = "the saved game; the load menu lists the slots whose file is "
              "there"},
    {.pattern = "CHRDAT<S><N>.SAV",
     .kind = save_file_kind::member,
     .required = true,
     .about = "one party member's record, written for every member of the "
              "party the save was taken from"},
    {.pattern = "CHRDAT<S><N>.STF",
     .kind = save_file_kind::member,
     .required = false,
     .about = "what that member carries; absent for a member who carries "
              "nothing"},
    {.pattern = "CHRDAT<S><N>.SFX",
     .kind = save_file_kind::member,
     .required = false,
     .about = "the effects that member is under; absent for a member under "
              "none"},
    {.pattern = "VAULT.DAT",
     .kind = save_file_kind::vault,
     .required = false,
     .about = "what has been deposited at the town's vault: one file for "
              "every slot, written at the deposit"},
    {.pattern = "AFMAP<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: what the automap had explored when slot <S> "
              "was written"},
    {.pattern = "AFSEEN<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: which journal entries the game had cited "
              "when slot <S> was written"},
    {.pattern = "AFMODE<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: whether that slot's party plays in story "
              "mode"},
    {.pattern = "BLADES.CFG",
     .kind = save_file_kind::config,
     .required = false,
     .about = "the program's settings, read at boot and written by the "
              "seller's launcher: a game file, not a playthrough's",
     .anchor = save_file_anchor::current_directory},
    {.pattern = "<NAME>.WHO",
     .kind = save_file_kind::character,
     .required = false,
     .about = "a character kept under a name the player chose; a member "
              "removed from the party is written as one"},
    {.pattern = "<NAME>.STF",
     .kind = save_file_kind::character,
     .required = false,
     .about = "what that character carries"},
    {.pattern = "<NAME>.SFX",
     .kind = save_file_kind::character,
     .required = false,
     .about = "the effects that character is under"},
}};

constexpr save_layer secret{
    .fingerprint =
        "8b937984878ec72aa531335dd381a21bda67675408b5fd8e716a35ccd049999e",
    .slots = "ABCDEFGHIJ",
    .members = 8,
    .files = secret_files,
};

/// Pools of Darkness. The vault is a slot's here: `TMPVAULT.DAT` is the
/// party's own while it plays, and a save keeps it under the slot's letter.
constexpr std::array<save_file, 13> pools_files{{
    {.pattern = "SAVGAM<S>.PTY",
     .kind = save_file_kind::slot,
     .required = true,
     .about = "the saved game; the load menu lists the slots whose file is "
              "there"},
    {.pattern = "CHRDAT<S><N>.SAV",
     .kind = save_file_kind::member,
     .required = true,
     .about = "one party member's record, written for every member of the "
              "party the save was taken from"},
    {.pattern = "CHRDAT<S><N>.THG",
     .kind = save_file_kind::member,
     .required = false,
     .about = "what that member carries; absent for a member who carries "
              "nothing"},
    {.pattern = "CHRDAT<S><N>.EFX",
     .kind = save_file_kind::member,
     .required = false,
     .about = "the effects that member is under; absent for a member under "
              "none"},
    {.pattern = "VAULT<S>.DAT",
     .kind = save_file_kind::vault,
     .required = false,
     .about = "what the party had in the vault when slot <S> was written"},
    {.pattern = "TMPVAULT.DAT",
     .kind = save_file_kind::vault,
     .required = false,
     .about = "what the party being played has in the vault, between one "
              "save and the next"},
    {.pattern = "AFMAP<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: what the automap had explored when slot <S> "
              "was written"},
    {.pattern = "AFSEEN<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: which journal entries the game had cited "
              "when slot <S> was written"},
    {.pattern = "AFMODE<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: whether that slot's party plays in story "
              "mode"},
    {.pattern = "POOL4.CFG",
     .kind = save_file_kind::config,
     .required = false,
     .about = "the program's settings, read at boot and written by the "
              "setup program beside it: a game file, not a playthrough's",
     .anchor = save_file_anchor::current_directory},
    {.pattern = "<NAME>.PC",
     .kind = save_file_kind::character,
     .required = false,
     .about = "a character kept under a name the player chose; a member "
              "removed from the party is written as one"},
    {.pattern = "<NAME>.THG",
     .kind = save_file_kind::character,
     .required = false,
     .about = "what that character carries"},
    {.pattern = "<NAME>.EFX",
     .kind = save_file_kind::character,
     .required = false,
     .about = "the effects that character is under"},
}};

constexpr save_layer pools{
    .fingerprint =
        "35ad635e558852925b7028a921aacafc2df8e84be24a8a1136c6267471948d69",
    .slots = "ABCDEFGHIJ",
    .members = 8,
    .files = pools_files,
};

/// Champions of Krynn, with Secret of the Silver Blades' names and no vault.
constexpr std::array<save_file, 11> champions_files{{
    {.pattern = "SAVGAM<S>.DAT",
     .kind = save_file_kind::slot,
     .required = true,
     .about =
         "the saved game; the load menu lists the slots whose file is there"},
    {.pattern = "CHRDAT<S><N>.SAV",
     .kind = save_file_kind::member,
     .required = true,
     .about = "one party member's record, written for every member of the "
              "party the save was taken from"},
    {.pattern = "CHRDAT<S><N>.STF",
     .kind = save_file_kind::member,
     .required = false,
     .about =
         "what that member carries; absent for a member who carries nothing"},
    {.pattern = "CHRDAT<S><N>.SFX",
     .kind = save_file_kind::member,
     .required = false,
     .about =
         "the effects that member is under; absent for a member under none"},
    {.pattern = "AFMAP<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: what the automap had explored when slot <S> "
              "was written"},
    {.pattern = "AFSEEN<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: which journal entries the game had cited when "
              "slot <S> was written"},
    {.pattern = "AFMODE<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: whether that slot's party plays in story "
              "mode"},
    {.pattern = "KRYNN.CFG",
     .kind = save_file_kind::config,
     .required = false,
     .about = "the program's settings, read at boot and written by the "
              "seller's launcher: a game file, not a playthrough's",
     .anchor = save_file_anchor::current_directory},
    {.pattern = "<NAME>.WHO",
     .kind = save_file_kind::character,
     .required = false,
     .about = "a character kept under a name the player chose; a member "
              "removed from the party is written as one"},
    {.pattern = "<NAME>.STF",
     .kind = save_file_kind::character,
     .required = false,
     .about = "what that character carries"},
    {.pattern = "<NAME>.SFX",
     .kind = save_file_kind::character,
     .required = false,
     .about = "the effects that character is under"},
}};

constexpr save_layer champions{
    .fingerprint =
        "e51d88ecef07cffe4a14036de3dbdc6ce7e7ff0db7482f3771d6f99eb7bbb956",
    .slots = "ABCDEFGHIJ",
    .members = 8,
    .files = champions_files,
};

/// Death Knights of Krynn. A member is up to four files: the record, the
/// spells, what is carried and the effects.
constexpr std::array<save_file, 15> knights_files{{
    {.pattern = "SAVGAM<S>.PTY",
     .kind = save_file_kind::slot,
     .required = true,
     .about =
         "the saved game; the load menu lists the slots whose file is there"},
    {.pattern = "CHRDAT<S><N>.GAM",
     .kind = save_file_kind::member,
     .required = true,
     .about = "one party member's record, written for every member of the "
              "party the save was taken from"},
    {.pattern = "CHRDAT<S><N>.WIZ",
     .kind = save_file_kind::member,
     .required = false,
     .about = "the spells that member knows and has in memory; absent for a "
              "member who casts none"},
    {.pattern = "CHRDAT<S><N>.JNK",
     .kind = save_file_kind::member,
     .required = false,
     .about =
         "what that member carries; absent for a member who carries nothing"},
    {.pattern = "CHRDAT<S><N>.EFF",
     .kind = save_file_kind::member,
     .required = false,
     .about =
         "the effects that member is under; absent for a member under none"},
    {.pattern = "VAULT<S>.DAT",
     .kind = save_file_kind::vault,
     .required = false,
     .about = "what the party had in the vault when slot <S> was written"},
    {.pattern = "TMPVAULT.DAT",
     .kind = save_file_kind::vault,
     .required = false,
     .about = "what the party being played has in the vault, between one save "
              "and the next"},
    {.pattern = "AFMAP<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: what the automap had explored when slot <S> "
              "was written"},
    {.pattern = "AFSEEN<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: which journal entries the game had cited when "
              "slot <S> was written"},
    {.pattern = "AFMODE<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: whether that slot's party plays in story "
              "mode"},
    {.pattern = "DKK.CFG",
     .kind = save_file_kind::config,
     .required = false,
     .about = "the program's settings, read at boot and written by the "
              "seller's launcher: a game file, not a playthrough's",
     .anchor = save_file_anchor::current_directory},
    {.pattern = "<NAME>.PC",
     .kind = save_file_kind::character,
     .required = false,
     .about = "a character kept under a name the player chose; a member "
              "removed from the party is written as one"},
    {.pattern = "<NAME>.WIZ",
     .kind = save_file_kind::character,
     .required = false,
     .about = "that character's spells"},
    {.pattern = "<NAME>.JNK",
     .kind = save_file_kind::character,
     .required = false,
     .about = "what that character carries"},
    {.pattern = "<NAME>.EFF",
     .kind = save_file_kind::character,
     .required = false,
     .about = "the effects that character is under"},
}};

constexpr save_layer knights{
    .fingerprint =
        "91b672327e7a950bcf8f044990156bbe254103c79820a4b07433aee86d3dde40",
    .slots = "ABCDEFGHIJ",
    .members = 8,
    .files = knights_files,
};

/// The Dark Queen of Krynn: a slot is one file, the party in it.
constexpr std::array<save_file, 7> queen_files{{
    {.pattern = "SAVGAM<S>.QSV",
     .kind = save_file_kind::slot,
     .required = true,
     .about = "the saved game, the whole party in it; the load menu lists the "
              "slots whose file is there"},
    {.pattern = "VAULT<S>.DAT",
     .kind = save_file_kind::vault,
     .required = false,
     .about = "what the party had in the vault when slot <S> was written"},
    {.pattern = "AFMAP<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: what the automap had explored when slot <S> "
              "was written"},
    {.pattern = "AFSEEN<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: which journal entries the game had cited when "
              "slot <S> was written"},
    {.pattern = "AFMODE<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: whether that slot's party plays in story "
              "mode"},
    {.pattern = "DISK1\\DQK.CFG",
     .kind = save_file_kind::config,
     .required = false,
     .about = "the program's settings, read at boot and written by the setup "
              "program beside it: a game file, not a playthrough's",
     .anchor = save_file_anchor::current_directory},
    {.pattern = "<NAME>.QCH",
     .kind = save_file_kind::character,
     .required = false,
     .about = "a character kept under a name the player chose, with what it "
              "carries and knows"},
}};

constexpr save_layer queen{
    .fingerprint =
        "6b0a9ac5c873997087f1f3f626334a71092fe7c8d1e92ce7f72869a59931f837",
    .slots = "ABCDEFGHIJ",
    .members = 8,
    .files = queen_files,
};

/// Gateway to the Savage Frontier, with Curse of the Azure Bonds' names, and a
/// vault that is a slot's: `VAULT.DAT` is the party's own while it plays, and a
/// save keeps it as `VAULT.` and the slot's letter.
constexpr std::array<save_file, 13> gateway_files{{
    {.pattern = "SAVGAM<S>.DAT",
     .kind = save_file_kind::slot,
     .required = true,
     .about = "the saved game; the load menu lists the slots whose file "
              "is there"},
    {.pattern = "CHRDAT<S><N>.SAV",
     .kind = save_file_kind::member,
     .required = true,
     .about = "one party member's record, written for every member of the "
              "party the save was taken from"},
    {.pattern = "CHRDAT<S><N>.SWG",
     .kind = save_file_kind::member,
     .required = false,
     .about = "what that member carries; absent for a member who carries "
              "nothing"},
    {.pattern = "CHRDAT<S><N>.FX",
     .kind = save_file_kind::member,
     .required = false,
     .about = "the effects that member is under; absent for a member "
              "under none"},
    {.pattern = "VAULT.<S>",
     .kind = save_file_kind::vault,
     .required = false,
     .about = "what the party had in the vault when slot <S> was written"},
    {.pattern = "VAULT.DAT",
     .kind = save_file_kind::vault,
     .required = false,
     .about = "what the party being played has in the vault, between one "
              "save and the next"},
    {.pattern = "AFMAP<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: what the automap had explored when slot "
              "<S> was written"},
    {.pattern = "AFSEEN<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: which journal entries the game had cited "
              "when slot <S> was written"},
    {.pattern = "AFMODE<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: whether that slot's party plays in story "
              "mode"},
    {.pattern = "GAME.CFG",
     .kind = save_file_kind::config,
     .required = false,
     .about = "the program's settings, read at boot and written by the "
              "setup program beside it: a game file, not a playthrough's",
     .anchor = save_file_anchor::current_directory},
    {.pattern = "<NAME>.GUY",
     .kind = save_file_kind::character,
     .required = false,
     .about = "a character kept under a name the player chose; the party "
              "menu's ADD lists them, and a save takes away the ones that "
              "joined"},
    {.pattern = "<NAME>.SWG",
     .kind = save_file_kind::character,
     .required = false,
     .about = "what that character carries"},
    {.pattern = "<NAME>.FX",
     .kind = save_file_kind::character,
     .required = false,
     .about = "the effects that character is under"},
}};

constexpr save_layer gateway{
    .fingerprint =
        "0222834b801d9bae16b50ede0b1e738be5aa4803440980915081a1e5cfca5c00",
    .slots = "ABCDEFGHIJ",
    .members = 8,
    .files = gateway_files,
};

/// Treasures of the Savage Frontier, with Pools of Darkness' names.
constexpr std::array<save_file, 13> treasures_files{{
    {.pattern = "SAVGAM<S>.PTY",
     .kind = save_file_kind::slot,
     .required = true,
     .about = "the saved game; the load menu lists the slots whose file "
              "is there"},
    {.pattern = "CHRDAT<S><N>.SAV",
     .kind = save_file_kind::member,
     .required = true,
     .about = "one party member's record, written for every member of the "
              "party the save was taken from"},
    {.pattern = "CHRDAT<S><N>.THG",
     .kind = save_file_kind::member,
     .required = false,
     .about = "what that member carries; absent for a member who carries "
              "nothing"},
    {.pattern = "CHRDAT<S><N>.EFX",
     .kind = save_file_kind::member,
     .required = false,
     .about = "the effects that member is under; absent for a member "
              "under none"},
    {.pattern = "VAULT<S>.DAT",
     .kind = save_file_kind::vault,
     .required = false,
     .about = "what the party had in the vault when slot <S> was written"},
    {.pattern = "TMPVAULT.DAT",
     .kind = save_file_kind::vault,
     .required = false,
     .about = "what the party being played has in the vault, between one "
              "save and the next"},
    {.pattern = "AFMAP<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: what the automap had explored when slot "
              "<S> was written"},
    {.pattern = "AFSEEN<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: which journal entries the game had cited "
              "when slot <S> was written"},
    {.pattern = "AFMODE<S>.DAT",
     .kind = save_file_kind::sidecar,
     .required = false,
     .about = "this build's own: whether that slot's party plays in story "
              "mode"},
    {.pattern = "TREASURE.CFG",
     .kind = save_file_kind::config,
     .required = false,
     .about = "the program's settings, read at boot and written by the "
              "setup program beside it: a game file, not a playthrough's",
     .anchor = save_file_anchor::current_directory},
    {.pattern = "<NAME>.PC",
     .kind = save_file_kind::character,
     .required = false,
     .about = "a character kept under a name the player chose; a member "
              "removed from the party is written as one"},
    {.pattern = "<NAME>.THG",
     .kind = save_file_kind::character,
     .required = false,
     .about = "what that character carries"},
    {.pattern = "<NAME>.EFX",
     .kind = save_file_kind::character,
     .required = false,
     .about = "the effects that character is under"},
}};

constexpr save_layer treasures{
    .fingerprint =
        "50bc5fa7f04b611eb5446d02c2b4d5bfe76d35b34f2fb5c57a8cfce8f6a3e86f",
    .slots = "ABCDEFGHIJ",
    .members = 8,
    .files = treasures_files,
};

constexpr std::array<const save_layer*, 9> table{
    {&baseline, &curse, &secret, &pools, &champions, &knights, &queen, &gateway,
     &treasures}};

/// The whole of one component's text. A `dos_name` is canonical and
/// upper-cased already, so nothing here folds case.
[[nodiscard]] std::string_view text_of(const dos_name& name) noexcept {
  const std::span<const char> chars = name.text();
  return {chars.data(), chars.size()};
}

/// `path` as spelled from `directory`, which it has to be under: a leaf,
/// or for a file a program keeps one directory down, that directory and
/// the leaf. Empty for a path that is anywhere else.
struct spelled_below {
  std::array<char, 32> text{};
  std::size_t size{0};
  [[nodiscard]] std::string_view view() const noexcept {
    return {text.data(), size};
  }
};
[[nodiscard]] spelled_below below(const dos_path& path,
                                  const dos_path& directory) noexcept {
  spelled_below out;
  if (path.depth() <= directory.depth() ||
      path.depth() > directory.depth() + 2) {
    return out;
  }
  for (std::size_t i = 0; i < directory.depth(); ++i) {
    if (text_of(path.component(i)) != text_of(directory.component(i))) {
      return out;
    }
  }
  for (std::size_t i = directory.depth(); i < path.depth(); ++i) {
    if (out.size != 0) {
      out.text[out.size++] = '\\';
    }
    for (const char ch : text_of(path.component(i))) {
      out.text[out.size++] = ch;
    }
  }
  return out;
}

/// Whether `pattern` describes `text`, filling in what its placeholders
/// stood for.
///
/// One pass, no backtracking: every placeholder in this table is
/// followed by a literal that ends it — a slot letter and a member index
/// are one character each, and a `<NAME>` runs to the dot before the
/// extension — so there is never a choice to make and never a reason to
/// take one back.
[[nodiscard]] bool matches(std::string_view pattern, std::string_view text,
                           const save_layer& layer,
                           save_layer_row& found) noexcept {
  std::size_t p = 0;
  std::size_t t = 0;
  while (p < pattern.size()) {
    if (pattern.compare(p, 3, "<S>") == 0) {
      if (t >= text.size() ||
          layer.slots.find(text[t]) == std::string_view::npos) {
        return false;
      }
      found.slot = text[t];
      p += 3;
      t += 1;
    } else if (pattern.compare(p, 3, "<N>") == 0) {
      if (t >= text.size() || text[t] < '1' ||
          text[t] > static_cast<char>('0' + layer.members)) {
        return false;
      }
      found.member = static_cast<std::uint8_t>(text[t] - '0');
      p += 3;
      t += 1;
    } else if (pattern.compare(p, 6, "<NAME>") == 0) {
      const std::size_t began = t;
      while (t < text.size() && text[t] != '.' && text[t] != '\\') {
        ++t;
      }
      const std::size_t length = t - began;
      if (length == 0 || length > 8) {
        return false;
      }
      p += 6;
    } else {
      if (t >= text.size() || text[t] != pattern[p]) {
        return false;
      }
      ++p;
      ++t;
    }
  }
  return t == text.size();
}

}  // namespace

const char* save_file_kind_name(save_file_kind kind) noexcept {
  switch (kind) {
    case save_file_kind::member:
      return "member";
    case save_file_kind::roster:
      return "roster";
    case save_file_kind::character:
      return "character";
    case save_file_kind::config:
      return "config";
    case save_file_kind::sidecar:
      return "sidecar";
    case save_file_kind::vault:
      return "vault";
    case save_file_kind::slot:
      break;
  }
  return "slot";
}

const save_layer* save_layer_for(const sha256_digest& program) noexcept {
  for (const save_layer* known : table) {
    if (digest_is(program, known->fingerprint)) {
      return known;
    }
  }
  return nullptr;
}

save_layer_row match_save_file(const save_layer& layer,
                               const save_layer_places& places,
                               const dos_path& path) noexcept {
  if (path.is_root()) {
    return {};
  }
  for (std::size_t i = 0; i < layer.files.size(); ++i) {
    const save_file& row = layer.files[i];
    const spelled_below spelled = below(path, places.of(row.anchor));
    save_layer_row found;
    if (spelled.size != 0 &&
        matches(row.pattern, spelled.view(), layer, found)) {
      found.file = &row;
      found.index = i;
      return found;
    }
  }
  return {};
}

std::size_t spell_save_pattern(const save_file& file,
                               const save_layer_places& places,
                               std::span<char> out) noexcept {
  std::size_t used = 0;
  const auto put = [&](char ch) {
    if (used + 1 < out.size()) {
      out[used] = ch;
    }
    ++used;
  };
  const dos_path& directory = places.of(file.anchor);
  for (std::size_t i = 0; i < directory.depth(); ++i) {
    for (const char ch : text_of(directory.component(i))) {
      put(ch);
    }
    put('\\');
  }
  for (const char ch : file.pattern) {
    put(ch);
  }
  if (out.empty() || used + 1 > out.size()) {
    if (!out.empty()) {
      out[0] = '\0';
    }
    return 0;
  }
  out[used] = '\0';
  return used;
}

const char* save_directory_trouble_name(save_directory_trouble what) noexcept {
  switch (what) {
    case save_directory_trouble::no_config:
      return "no-config";
    case save_directory_trouble::unreadable:
      return "unreadable";
    case save_directory_trouble::too_short:
      return "too-short";
    case save_directory_trouble::not_a_path:
      return "not-a-path";
    case save_directory_trouble::none:
      break;
  }
  return "none";
}

namespace {

/// Where in a configuration file a directory is said: a line of it, or the
/// offset of a zero-terminated path, and what goes under that path.
struct said_at {
  std::size_t line{0};
  std::size_t offset{0};
  std::string_view under{};
};

/// As much of a configuration file as is ever looked at. The lines wanted
/// are short and near the top; this is far more than they have ever needed.
using configuration_bytes = std::array<std::uint8_t, 512>;

/// Line `wanted` of `bytes`, or empty: the file ends before it, or it is an
/// empty one, or it runs off the end of what was read, which is not read as
/// if it had ended there. Lines end at LF; a CR before it is part of the
/// ending, not the line.
[[nodiscard]] std::span<const std::uint8_t> line_of(
    std::span<const std::uint8_t> bytes, std::size_t wanted) {
  std::size_t line = 1;
  std::size_t begins = 0;
  std::size_t ends = bytes.size();
  bool terminated = false;
  for (std::size_t i = 0; i < bytes.size(); ++i) {
    if (bytes[i] != '\n') {
      continue;
    }
    if (line == wanted) {
      ends = i;
      terminated = true;
      break;
    }
    ++line;
    begins = i + 1;
  }
  const bool whole_file = bytes.size() < configuration_bytes{}.size();
  if (line != wanted || (!terminated && !whole_file)) {
    return {};
  }
  if (ends > begins && bytes[ends - 1] == '\r') {
    --ends;
  }
  return bytes.subspan(begins, ends - begins);
}

/// The path at `offset`, up to its zero, or empty: there is none, or the
/// file ends in the middle of it.
[[nodiscard]] std::span<const std::uint8_t> path_at(
    std::span<const std::uint8_t> bytes, std::size_t offset) {
  if (offset == 0) {
    return {};
  }
  std::size_t at = offset;
  while (at < bytes.size() && bytes[at] != 0) {
    ++at;
  }
  return at < bytes.size() ? bytes.subspan(offset, at - offset)
                           : std::span<const std::uint8_t>{};
}

[[nodiscard]] save_directory_answer read_directory(
    filesystem& fs, const dos_path& current_directory,
    said_at (*where)(const launcher_configuration&)) {
  save_directory_answer answer;
  const found_configuration config =
      find_configuration_in(fs, current_directory);
  if (!config.found()) {
    answer.trouble = save_directory_trouble::no_config;
    return answer;
  }
  answer.configuration = config.layout;

  configuration_bytes bytes{};
  const vfs_result<file_handle> file =
      fs.open(config.path, open_mode::read_only);
  if (!file.ok()) {
    answer.trouble = save_directory_trouble::unreadable;
    return answer;
  }
  const vfs_result<std::size_t> got = fs.read(file.value, bytes);
  static_cast<void>(fs.close(file.value));
  if (!got.ok()) {
    answer.trouble = save_directory_trouble::unreadable;
    return answer;
  }

  const said_at place = where(*config.layout);
  const std::span<const std::uint8_t> whole(bytes.data(), got.value);
  const std::span<const std::uint8_t> said = place.line != 0
                                                 ? line_of(whole, place.line)
                                                 : path_at(whole, place.offset);
  if (said.empty()) {
    answer.trouble = save_directory_trouble::too_short;
    return answer;
  }

  std::array<char, configuration_bytes{}.size()> text{};
  std::size_t length = 0;
  const auto put = [&](char ch) {
    if (length < text.size()) {
      text[length++] = ch;
    }
  };
  for (const std::uint8_t byte : said) {
    put(static_cast<char>(byte));
  }
  if (!place.under.empty()) {
    put('\\');
    for (const char ch : place.under) {
      put(ch);
    }
  }
  const vfs_result<dos_path> directory = canonicalize(
      current_directory, std::span<const char>(text.data(), length));
  if (!directory.ok()) {
    answer.trouble = save_directory_trouble::not_a_path;
    return answer;
  }
  answer.directory = directory.value;
  answer.trouble = save_directory_trouble::none;
  return answer;
}

}  // namespace

save_directory_answer read_save_directory(filesystem& fs,
                                          const dos_path& current_directory) {
  return read_directory(fs, current_directory,
                        [](const launcher_configuration& layout) {
                          return said_at{.line = layout.save_line,
                                         .offset = layout.save_at,
                                         .under = layout.save_under};
                        });
}

save_directory_answer read_earlier_saves_directory(
    filesystem& fs, const dos_path& current_directory) {
  return read_directory(fs, current_directory,
                        [](const launcher_configuration& layout) {
                          return said_at{.line = layout.earlier_saves_line,
                                         .offset = layout.earlier_saves_at};
                        });
}

bool save_layer_places_of(filesystem& fs, const dos_path& current_directory,
                          save_layer_places& places) {
  const save_directory_answer saves =
      read_save_directory(fs, current_directory);
  if (!saves.ok()) {
    return false;
  }
  places.save_directory = saves.directory;
  places.current_directory = current_directory;
  return true;
}

}  // namespace amberfolio::machine
