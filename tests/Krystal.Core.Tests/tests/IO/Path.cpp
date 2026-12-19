#include "Krystal.Core/IO/Path.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Move.hpp"

namespace krys::io::tests
{
  using path = std::filesystem::path;

  TEST_CASE("Path: construction, copies and moves", "[IO]")
  {
    krys::io::Path empty("");
    CHECK_FALSE(empty);
    CHECK(empty.ToString().empty());
    CHECK(empty.ParentPath().ToString().empty());
    CHECK(empty.Filename().ToString().empty());
    CHECK(empty.Extension().ToString().empty());

    krys::io::Path p("foo/bar.txt");
    CHECK(p);
    CHECK(p.ToString() == "foo/bar.txt");

    const krys::io::Path &copy(p);
    CHECK(copy.ToString() == "foo/bar.txt");
    krys::io::Path moved(krys::move(p));
    CHECK(moved.ToString() == "foo/bar.txt");
  }

  TEST_CASE("Path: /, /=, == and !=", "[IO]")
  {
    auto joined = krys::io::Path("foo") / krys::io::Path("baz");
    CHECK(joined.ToString() == "foo/baz");
    CHECK(joined / krys::io::Path("bar.txt") == krys::io::Path("foo/baz/bar.txt"));

    krys::io::Path p("foo");
    p /= krys::io::Path("bar.txt");
    CHECK(p.ToString() == "foo/bar.txt");

    CHECK(krys::io::Path("a/b") == krys::io::Path("a/b"));
    CHECK_FALSE(krys::io::Path("a/b") == krys::io::Path("a/c"));
    CHECK(krys::io::Path("a/b") != krys::io::Path("a/c"));
    CHECK_FALSE(krys::io::Path("a/b") != krys::io::Path("a/b"));
  }

  TEST_CASE("Path: its parent path, filename and extension", "[IO]")
  {
    CHECK(krys::io::Path("a/b/c.txt").ParentPath().ToString() == "a/b");

    CHECK(krys::io::Path("a/b/c.txt").Filename().ToString() == "c.txt");
    CHECK(krys::io::Path("a/b/").Filename().ToString().empty());
    CHECK(krys::io::Path("a/file.txt").HasFilename());
    CHECK_FALSE(krys::io::Path("a/").HasFilename());

    CHECK(krys::io::Path("file.txt").Extension().ToString() == ".txt");
    CHECK(krys::io::Path("file").Extension().ToString().empty());
    CHECK(krys::io::Path("file.txt").HasExtension());
    CHECK_FALSE(krys::io::Path("file").HasExtension());
  }

  TEST_CASE("Path: StartsWith, RelativePath and Normalise", "[IO]")
  {
    using krys::io::Path;

    CHECK(Path("a/b/c.txt").StartsWith(Path("a/b")));
    CHECK_FALSE(Path("a/b/c.txt").StartsWith(Path("x/y")));

    CHECK(Path("a/b/c.txt").RelativePath(Path("a")).ToString() == "b/c.txt");
    CHECK(Path("a/b/c.txt").RelativePath(Path("x/y")).ToString() == "../../a/b/c.txt");
    CHECK(Path("a").RelativePath(Path("a")).ToString() == ".");
    CHECK(Path("a").RelativePath(Path("")).ToString() == "a");

    CHECK(Path("a/./b").Normalise().ToString() == string("a/b"));
    CHECK(Path("a/b/../c").Normalise().ToString() == string("a/c"));
    CHECK(Path("a//b").Normalise().ToString() == string("a/b"));
  }
}
