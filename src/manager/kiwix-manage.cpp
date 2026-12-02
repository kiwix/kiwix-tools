/*
 * Copyright 2011-2019 Emmanuel Engelhart <kelson@kiwix.org>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU  General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 */

#include <docopt/docopt.h>
#include <kiwix/manager.h>
#include <kiwix/tools.h>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>

#include "../utils.h"
#include "../version.h"

using namespace std;

enum supportedAction { NONE, ADD, SHOW, REMOVE };

using DigestType = kiwix::Book::DigestType;

struct DigestOption {
  DigestType type;
  const char* option;     // command line option of the "add" action
  const char* label;      // label printed by the "show" action
  size_t hexLength;       // expected number of hexadecimal digits
};

static const DigestOption digestOptions[] = {
  {DigestType::MD5,    "--md5",    "md5:\t\t",    32},
  {DigestType::SHA1,   "--sha1",   "sha1:\t\t",   40},
  {DigestType::SHA256, "--sha256", "sha256:\t\t", 64},
};

void show(const kiwix::Library& library, const std::string& bookId)
{
  try {
    auto& book = library.getBookById(bookId);
    std::cout << "id:\t\t" << book.getId() << std::endl
              << "path:\t\t" << book.getPath() << std::endl;
    using LinkKind = kiwix::Book::AcquisitionLinkKind;
    const std::pair<LinkKind, const char*> linkKinds[] = {
      {LinkKind::DIRECT,     "url:\t\t"},
      {LinkKind::MAGNET,     "url (magnet):\t"},
      {LinkKind::META4,      "url (meta4):\t"},
      {LinkKind::BITTORRENT, "url (torrent):\t"},
    };
    for (const auto& linkKind: linkKinds) {
      const auto& url = book.getUrl(linkKind.first);
      if (!url.empty()) {
        std::cout << linkKind.second << url << std::endl;
      }
    }
    for (const auto& digestOption: digestOptions) {
      const auto& digest = book.getDigest(digestOption.type);
      if (!digest.empty()) {
        std::cout << digestOption.label << digest << std::endl;
      }
    }
    std::cout << "title:\t\t" << book.getTitle() << std::endl
              << "name:\t\t" << book.getName() << std::endl
              << "tags:\t\t" << book.getTags() << std::endl
              << "description:\t" << book.getDescription() << std::endl
              << "creator:\t" << book.getCreator() << std::endl
              << "date:\t\t" << book.getDate() << std::endl
              << "articleCount:\t" << book.getArticleCount() << std::endl
              << "mediaCount:\t" << book.getMediaCount() << std::endl
              << "size:\t\t" << kiwix::beautifyFileSize(book.getSize()) << std::endl;
  } catch (std::out_of_range&) {
     std::cout << "No book " << bookId << " in the library" << std::endl;
  }
  std::cout << std::endl;
}

// Older version of docopt doesn't declare Options. Let's declare it ourself.
using Options = std::map<std::string, docopt::value>;


/* Print correct console usage options */
static const char USAGE[] =
R"(Manipulates the Kiwix library file

Usage:
 kiwix-manage LIBRARYPATH add [--zimPathToSave=<custom_zim_path>] [--url=<http_zim_url>] [--torrentUrl=<http_torrent_url>] [--meta4Url=<http_meta4_url>] [--magnetUrl=<magnet_url>] [--md5=<md5>] [--sha1=<sha1>] [--sha256=<sha256>] ZIMPATH ...
 kiwix-manage LIBRARYPATH (delete|remove) ZIMID ...
 kiwix-manage LIBRARYPATH show [ZIMID ...]
 kiwix-manage -v | --version
 kiwix-manage -h | --help

Arguments:
  LIBRARYPATH    The library file path (OPDS). Existing files must be in OPDS
                 format; new files are created in OPDS format.
  ZIMID          ZIM file unique ID.
  ZIMPATH        A path to a ZIM to add.

Options:
  Custom options for "add" action:
    --zimPathToSave=<custom_zim_path>  Replace the current ZIM file path (single ZIM only)
    --url=<http_zim_url>               Create an "url" attribute for the online version of a single ZIM file
    --torrentUrl=<http_torrent_url>    Create a torrent "url" attribute for a single ZIM file
    --meta4Url=<http_meta4_url>        Create a meta4 "url" attribute for a single ZIM file
    --magnetUrl=<magnet_url>           Create a magnet "url" attribute for a single ZIM file
    --md5=<md5>                        Set the MD5 digest of a single ZIM file
    --sha1=<sha1>                      Set the SHA-1 digest of a single ZIM file
    --sha256=<sha256>                  Set the SHA-256 digest of a single ZIM file

  Other options:
    -h --help                          Print this help
    -v --version                       Print the software version

Examples:
 Add ZIM files to library:       kiwix-manage my_library.opds add first.zim second.zim
 Remove ZIM files from library:  kiwix-manage my_library.opds remove e5c2c003-b49e-2756-5176-5d9c86393dd9
 Show all library ZIM files:     kiwix-manage my_library.opds show

Documentation:
  Source code  https://github.com/kiwix/kiwix-tools
  More info    https://wiki.kiwix.org/wiki/kiwix-manage
)";

int handle_show(const kiwix::Library& library, const std::string& libraryPath,
                 const Options& options)
{
  if (options.at("ZIMID").asStringList().empty()) {
    auto booksIds = library.getBooksIds();
    for(auto& bookId: booksIds) {
      show(library, bookId);
    }
  } else {
    auto bookIds = options.at("ZIMID").asStringList();
    for(auto& bookId: bookIds) {
       show(library, bookId);
    }
  }

  return(0);
}

static bool hasAmbiguousAddOptions(const Options& options)
{
  const auto zimPaths = options.at("ZIMPATH").asStringList();
  const bool hasCustomPath = static_cast<bool>(options.at("--zimPathToSave"));
  const bool hasUrl = static_cast<bool>(options.at("--url"))
                   || static_cast<bool>(options.at("--torrentUrl"))
                   || static_cast<bool>(options.at("--meta4Url"))
                   || static_cast<bool>(options.at("--magnetUrl"));
  bool hasDigest = false;
  for (const auto& digestOption: digestOptions) {
    hasDigest = hasDigest || static_cast<bool>(options.at(digestOption.option));
  }
  return zimPaths.size() > 1 && (hasCustomPath || hasUrl || hasDigest);
}

static bool isHexDigest(const std::string& value, size_t hexLength)
{
  return value.size() == hexLength
      && std::all_of(value.begin(), value.end(),
                     [](unsigned char c) { return std::isxdigit(c); });
}

/* Collect the digests given on the command line into `digests`, lowercased.
 * Return false (after printing an error) if one of them is malformed. */
static bool readDigestOptions(const Options& options,
                              kiwix::Book::Digests& digests)
{
  for (const auto& digestOption: digestOptions) {
    const auto& value = options.at(digestOption.option);
    if (!value.isString()) {
      continue;
    }
    std::string digest = value.asString();
    if (!isHexDigest(digest, digestOption.hexLength)) {
      std::cerr << "Invalid value '" << digest << "' for " << digestOption.option
                << ": expected " << digestOption.hexLength
                << " hexadecimal digits." << std::endl;
      return false;
    }
    std::transform(digest.begin(), digest.end(), digest.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    digests[digestOption.type] = digest;
  }
  return true;
}

int handle_add(kiwix::Library& library, kiwix::Manager& manager,
               const std::string& libraryPath, const Options& options)
{
  string zimPathToSave;
  using LinkKind = kiwix::Book::AcquisitionLinkKind;
  kiwix::Book::AcquisitionLinks urls;

  const std::pair<const char*, LinkKind> urlOptions[] = {
    {"--url",        LinkKind::DIRECT},
    {"--torrentUrl", LinkKind::BITTORRENT},
    {"--meta4Url",   LinkKind::META4},
    {"--magnetUrl",  LinkKind::MAGNET},
  };
  for (const auto& urlOption: urlOptions) {
    const auto& value = options.at(urlOption.first);
    if (value.isString()) {
      urls[urlOption.second] = value.asString();
    }
  }

  kiwix::Book::Digests digests;
  if (!readDigestOptions(options, digests)) {
    return 1;
  }
  bool hasDigest = false;
  for (const auto& digestOption: digestOptions) {
    hasDigest = hasDigest || !digests[digestOption.type].empty();
  }

  auto zimPaths = options.at("ZIMPATH").asStringList();
  const bool hasCustomPath = static_cast<bool>(options.at("--zimPathToSave"));

  for (auto& zimPath: zimPaths) {
    if (hasCustomPath) {
      zimPathToSave = options.at("--zimPathToSave").asString();
    } else {
      zimPathToSave = zimPath;
    }

    const auto bookId = manager.addBookFromPathAndGetId(zimPath, zimPathToSave, urls, false);
    if (bookId.empty()) {
      std::cerr << "Cannot add ZIM " << zimPath << " to the library." << std::endl;
      return 1;
    }

    /* The Manager API takes no digests: set them on the added book and
     * store it again (addBook() replaces the book with the same id). */
    if (hasDigest) {
      auto book = library.getBookByIdThreadSafe(bookId);
      for (const auto& digestOption: digestOptions) {
        book.setDigest(digestOption.type, digests[digestOption.type]);
      }
      library.addBook(book);
    }
  }

  return 0;
}

int handle_remove(kiwix::Library& library, const std::string& libraryPath,
                   const Options& options)
{
  const unsigned int totalBookCount = library.getBookCount(true, true);
  int exitCode = 0;

  if (!totalBookCount) {
    std::cerr << "Library is empty, no book to delete."
              << std::endl;
    return 1;
  }

  auto bookIds = options.at("ZIMID").asStringList();
  for (auto& bookId: bookIds) {
    if (!library.removeBookById(bookId)) {
      std::cerr << "Invalid book id '" << bookId << "'." << std::endl;
      exitCode = 1;
    }
  }

  return(exitCode);
}

int main(int argc, char** argv)
{
  supportedAction action = NONE;
  auto library = kiwix::Library::create();

  Options args;
  try {
    args = docopt::docopt_parse(USAGE, {argv+1, argv+argc}, false, false);
  } catch (docopt::DocoptArgumentError const & error ) {
    std::cerr << error.what() << std::endl;
    std::cerr << USAGE << std::endl;
    return -1;
  }

  if (args["--help"].asBool()) {
    std::cout << USAGE << std::endl;
    return 0;
  }

  if (args["--version"].asBool()) {
    version();
    return 0;
  }

  std::string libraryPath = args.at("LIBRARYPATH").asString();

  if (args.at("add").asBool())
    action = ADD;
  else if (args.at("show").asBool())
    action = SHOW;
  else if (args.at("remove").asBool() || args.at("delete").asBool())
    action = REMOVE;

  if (action == ADD && hasAmbiguousAddOptions(args)) {
    std::cerr << "Cannot use --zimPathToSave, --url, --torrentUrl, --meta4Url, --magnetUrl, "
              << "--md5, --sha1 or --sha256 when adding multiple ZIM files. "
              << "Add each ZIM separately to set a custom path, URL or digest." << std::endl;
    return 1;
  }

  /* Try to read the file */
  libraryPath = kiwix::isRelativePath(libraryPath)
                    ? kiwix::computeAbsolutePath(kiwix::getCurrentDirectory(), libraryPath)
                    : libraryPath;

  const bool libraryFileExists = kiwix::fileExists(libraryPath);

  kiwix::Manager manager(library);
  if (!manager.readFile(libraryPath)) {
    if (reportIfOldLibraryXMLFile(libraryPath)) {
      return 1;
    }
    if (libraryFileExists || action!=ADD) {
      std::cerr << "Cannot read the library " << libraryPath << std::endl;
      return 1;
    }
  }

  /* SHOW */
  int exitCode = 0;
  switch (action) {
    case SHOW:
      exitCode = handle_show(*library, libraryPath, args);
      break;
    case ADD:
      exitCode = handle_add(*library, manager, libraryPath, args);
      break;
    case REMOVE:
      exitCode = handle_remove(*library, libraryPath, args);
      break;
    case NONE:
      break;
  }

  if (exitCode) {
    return exitCode;
  }

  /* Rewrite the library file in OPDS format. A pre-existing file is known to
   * be OPDS at this point, since any other file fails to be read above. */
  if (action == REMOVE || action == ADD) {
    if (!library->writeAsOPDS(libraryPath)) {
      std::cerr << "Cannot write the library " << libraryPath << std::endl;
      return 1;
    }
  }

  return 0;
}
