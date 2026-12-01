#include "Krystal.Web/Html/Mixins/HyperlinkElementUtils.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Net/Url.hpp"
#include "Krystal.Web/Html/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/Html/CustomElements/CustomElementReactionQueue.hpp"
#include "Krystal.Web/Html/Elements/Algorithms/HyperlinkAlgorithms.hpp"
#include "Krystal.Web/Html/Elements/HTMLElement.hpp"
#include <limits>

namespace krys::web::html::mixins
{
  // An element's url is HyperlinkAlgorithms::Href: an invalid URL is a null one, and reinitializing the
  // url is computing it again.

#pragma region HyperlinkElementUtils Mixin

  USVString HyperlinkElementUtils::Origin(const HTMLElement &element) noexcept
  {
    // 1. Reinitialize url.
    auto fullUrl = html::HyperlinkAlgorithms::Href(element);

    // 2. If this's url is null, return the empty string.
    if (!fullUrl.IsValid())
    {
      return {};
    }

    // 3. Return the serialization of this's url's origin.
    return SerializedOrigin(fullUrl);
  }

  USVString HyperlinkElementUtils::SerializedOrigin(const net::Url &url) noexcept
  {
    // https://url.spec.whatwg.org/#concept-url-origin
    if (url.ProtocolIsBlob())
    {
      // Let pathURL be the result of parsing the result of URL path serializing url. If pathURL's scheme is
      // "http" or "https", return pathURL's origin.
      net::Url pathUrl(url.Path());
      if (pathUrl.IsValid() && (pathUrl.ProtocolIs(u8"http") || pathUrl.ProtocolIs(u8"https")))
      {
        return SerializedOrigin(pathUrl);
      }
      return USVString(u8"null");
    }

    // https://html.spec.whatwg.org/multipage/browsers.html#ascii-serialisation-of-an-origin
    if (url.ProtocolIs(u8"ftp") || url.ProtocolIs(u8"http") || url.ProtocolIs(u8"https")
        || url.ProtocolIs(u8"ws") || url.ProtocolIs(u8"wss"))
    {
      // 2. Let result be origin's scheme.
      USVString result(url.Protocol());
      // 3. Append "://" to result.
      result += u8"://";
      // 4. Append origin's host, serialized, to result.
      // 5. If origin's port is non-null, append a U+003A COLON character (:), and origin's port, serialized,
      //    to result.
      result += url.HostAndPort();
      // 6. Return result.
      return result;
    }

    // The origin of a file URL is left to the implementation: like the other engines, it's `file://`.
    if (url.ProtocolIsFile())
    {
      return USVString(u8"file://");
    }

    // 1. If origin is an opaque origin, then return "null".
    return USVString(u8"null");
  }

  USVString HyperlinkElementUtils::Protocol(const HTMLElement &element) noexcept
  {
    // 1. Reinitialize url.
    auto fullUrl = html::HyperlinkAlgorithms::Href(element);
    if (net::ProtocolIsJavaScript(fullUrl.String()))
    {
      return USVString(u8"javascript:");
    }

    // 2. If this's url is null, return ":".
    // 3. Return this's url's scheme, followed by ":".
    // (An invalid URL's scheme is empty.)
    USVString result(fullUrl.Protocol());
    result += u8':';
    return result;
  }

  void HyperlinkElementUtils::Protocol(HTMLElement &element, DOMStringView value) noexcept
  {
    // 1. Reinitialize url.
    auto copy = html::HyperlinkAlgorithms::Href(element);

    // 2. If this's url is null, then return.
    if (!copy.IsValid())
    {
      return;
    }

    // 3. Basic URL parse the given value, followed by ":", with this's url as url and scheme start state as
    //    state override.
    copy.SetProtocol(value);

    // 4. Update href.
    UpdateHref(element, copy);
  }

  USVString HyperlinkElementUtils::Username(const HTMLElement &element) noexcept
  {
    // 1. Reinitialize url.
    // 2. If this's url is null, return the empty string.
    // 3. Return this's url's username.
    return USVString(html::HyperlinkAlgorithms::Href(element).EncodedUser());
  }

  void HyperlinkElementUtils::Username(HTMLElement &element, DOMStringView user) noexcept
  {
    // 1. Reinitialize url.
    // 2. Let url be this's url.
    auto fullUrl = html::HyperlinkAlgorithms::Href(element);

    // 3. If url is null or url cannot have a username/password/port, then return.
    if (!fullUrl.IsValid() || fullUrl.Host().empty() || fullUrl.ProtocolIsFile())
    {
      return;
    }

    // 4. Set the username, given url and the given value.
    fullUrl.SetUser(user);

    // 5. Update href.
    UpdateHref(element, fullUrl);
  }

  USVString HyperlinkElementUtils::Password(const HTMLElement &element) noexcept
  {
    // 1. Reinitialize url.
    // 2. Let url be this's url.
    // 3. If url is null, then return the empty string.
    // 4. Return url's password.
    return USVString(html::HyperlinkAlgorithms::Href(element).EncodedPassword());
  }

  void HyperlinkElementUtils::Password(HTMLElement &element, DOMStringView password) noexcept
  {
    // 1. Reinitialize url.
    // 2. Let url be this's url.
    auto fullUrl = html::HyperlinkAlgorithms::Href(element);

    // 3. If url is null or url cannot have a username/password/port, then return.
    if (!fullUrl.IsValid() || fullUrl.Host().empty() || fullUrl.ProtocolIsFile())
    {
      return;
    }

    // 4. Set the password, given url and the given value.
    fullUrl.SetPassword(password);

    // 5. Update href.
    UpdateHref(element, fullUrl);
  }

  USVString HyperlinkElementUtils::Host(const HTMLElement &element) noexcept
  {
    // 1. Reinitialize url.
    // 2. Let url be this's url.
    // 3. If url or url's host is null, return the empty string.
    // 4. If url's port is null, return url's host, serialized.
    // 5. Return url's host, serialized, followed by ":" and url's port, serialized.
    return USVString(html::HyperlinkAlgorithms::Href(element).HostAndPort());
  }

  void HyperlinkElementUtils::Host(HTMLElement &element, DOMStringView value) noexcept
  {
    // 1. Reinitialize url.
    // 2. Let url be this's url.
    auto fullUrl = html::HyperlinkAlgorithms::Href(element);

    // 3. If url is null or url has an opaque path, then return.
    if (!fullUrl.IsValid() || fullUrl.HasOpaquePath())
    {
      return;
    }

    // 4. Basic URL parse the given value, with url as url and host state as state override.
    // (An empty host fails for a special URL other than a file URL.)
    if (value.empty() && !fullUrl.ProtocolIsFile() && fullUrl.HasSpecialScheme())
    {
      return;
    }
    fullUrl.SetHostAndPort(value);

    // 5. Update href.
    if (fullUrl.IsValid())
    {
      UpdateHref(element, fullUrl);
    }
  }

  USVString HyperlinkElementUtils::Hostname(const HTMLElement &element) noexcept
  {
    // 1. Reinitialize url.
    // 2. Let url be this's url.
    // 3. If url or url's host is null, return the empty string.
    // 4. Return url's host, serialized.
    return USVString(html::HyperlinkAlgorithms::Href(element).Host());
  }

  void HyperlinkElementUtils::Hostname(HTMLElement &element, DOMStringView host) noexcept
  {
    // 1. Reinitialize url.
    // 2. Let url be this's url.
    auto fullUrl = html::HyperlinkAlgorithms::Href(element);

    // 3. If url is null or url has an opaque path, then return.
    if (!fullUrl.IsValid() || fullUrl.HasOpaquePath())
    {
      return;
    }

    // 4. Basic URL parse the given value, with url as url and hostname state as state override.
    // (An empty host fails for a special URL other than a file URL.)
    if (host.empty() && !fullUrl.ProtocolIsFile() && fullUrl.HasSpecialScheme())
    {
      return;
    }
    fullUrl.SetHost(host);

    // 5. Update href.
    if (fullUrl.IsValid())
    {
      UpdateHref(element, fullUrl);
    }
  }

  USVString HyperlinkElementUtils::Port(const HTMLElement &element) noexcept
  {
    // 1. Reinitialize url.
    // 2. Let url be this's url.
    // 3. If url or url's port is null, return the empty string.
    auto port = html::HyperlinkAlgorithms::Href(element).Port();
    if (!port)
    {
      return {};
    }

    // 4. Return url's port, serialized.
    return USVString(utf8_string(reinterpret_cast<const char8_t *>(std::to_string(*port).c_str())));
  }

  void HyperlinkElementUtils::Port(HTMLElement &element, DOMStringView value) noexcept
  {
    // 1. Reinitialize url.
    // 2. Let url be this's url.
    auto fullUrl = html::HyperlinkAlgorithms::Href(element);

    // 3. If url is null or url cannot have a username/password/port, then return.
    if (!fullUrl.IsValid() || fullUrl.Host().empty() || fullUrl.ProtocolIsFile())
    {
      return;
    }

    // 4. If the given value is the empty string, then set url's port to null.
    // 5. Otherwise, basic URL parse the given value, with url as url and port state as state override.
    // (ParsePort gives a null port for the empty string.)
    auto port = ParsePort(value, fullUrl.Protocol());
    if (!port)
    {
      return;
    }
    fullUrl.SetPort(*port);

    // 6. Update href.
    UpdateHref(element, fullUrl);
  }

  USVString HyperlinkElementUtils::Pathname(const HTMLElement &element) noexcept
  {
    // 1. Reinitialize url.
    // 2. Let url be this's url.
    // 3. If url is null, then return the empty string.
    // 4. Return the result of URL path serializing url.
    return USVString(html::HyperlinkAlgorithms::Href(element).Path());
  }

  void HyperlinkElementUtils::Pathname(HTMLElement &element, DOMStringView value) noexcept
  {
    // 1. Reinitialize url.
    // 2. Let url be this's url.
    auto fullUrl = html::HyperlinkAlgorithms::Href(element);

    // 3. If url is null or url has an opaque path, then return.
    if (!fullUrl.IsValid() || fullUrl.HasOpaquePath())
    {
      return;
    }

    // 4. Set url's path to the empty list.
    // 5. Basic URL parse the given value, with url as url and path start state as state override.
    fullUrl.SetPath(value);

    // 6. Update href.
    UpdateHref(element, fullUrl);
  }

  USVString HyperlinkElementUtils::Search(const HTMLElement &element) noexcept
  {
    // 1. Reinitialize url.
    // 2. Let url be this's url.
    // 3. If url is null, or url's query is either null or the empty string, return the empty string.
    // 4. Return "?", followed by url's query.
    auto fullUrl = html::HyperlinkAlgorithms::Href(element);
    return fullUrl.Query().empty() ? USVString() : USVString(fullUrl.QueryWithLeadingQuestionMark());
  }

  void HyperlinkElementUtils::Search(HTMLElement &element, DOMStringView value) noexcept
  {
    // 1. Reinitialize url.
    // 2. Let url be this's url.
    auto fullUrl = html::HyperlinkAlgorithms::Href(element);

    // 3. If url is null, terminate these steps.
    if (!fullUrl.IsValid())
    {
      return;
    }

    // 4. If the given value is the empty string, set url's query to null.
    if (value.empty())
    {
      fullUrl.SetQuery(utf8_stringview());
    }
    // 5. Otherwise:
    // 5a. Let input be the given value with a single leading "?" removed, if any.
    // 5b. Set url's query to the empty string.
    // 5c. Basic URL parse input, with url as url and query state as state override.
    else
    {
      // Make sure that '#' in the query does not leak to the hash.
      utf8_string query;
      query.reserve(value.size());
      for (auto c : value)
      {
        if (c == u8'#')
        {
          query += u8"%23";
        }
        else
        {
          query += c;
        }
      }
      fullUrl.SetQuery(query);
    }

    // 6. Update href.
    UpdateHref(element, fullUrl);
  }

  USVString HyperlinkElementUtils::Hash(const HTMLElement &element) noexcept
  {
    // 1. Reinitialize url.
    // 2. Let url be this's url.
    // 3. If url is null, or url's fragment is either null or the empty string, return the empty string.
    // 4. Return "#", followed by url's fragment.
    auto fullUrl = html::HyperlinkAlgorithms::Href(element);
    return fullUrl.FragmentIdentifier().empty()
             ? USVString()
             : USVString(fullUrl.FragmentIdentifierWithLeadingNumberSign());
  }

  void HyperlinkElementUtils::Hash(HTMLElement &element, DOMStringView value) noexcept
  {
    // 1. Reinitialize url.
    // 2. Let url be this's url.
    auto fullUrl = html::HyperlinkAlgorithms::Href(element);

    // 3. If url is null, then return.
    if (!fullUrl.IsValid())
    {
      return;
    }

    // 4. If the given value is the empty string, set url's fragment to null.
    if (value.empty())
    {
      fullUrl.RemoveFragmentIdentifier();
    }
    // 5. Otherwise:
    // 5a. Let input be the given value with a single leading "#" removed, if any.
    // 5b. Set url's fragment to the empty string.
    // 5c. Basic URL parse input, with url as url and fragment state as state override.
    else
    {
      fullUrl.SetFragmentIdentifier(value.starts_with(u8'#') ? value.substr(1) : value);
    }

    // 6. Update href.
    UpdateHref(element, fullUrl);
  }

  DOMString HyperlinkElementUtils::HrefLang(const HTMLElement &element) noexcept
  {
    return html::Reflect<DOMString>(element, u8"hreflang").value_or(u8"");
  }

  void HyperlinkElementUtils::HrefLang(HTMLElement &element, DOMString value) noexcept
  {
    html::Reflect<DOMString>(element, u8"hreflang", krys::move(value));
  }

  DOMString HyperlinkElementUtils::Type(const HTMLElement &element) noexcept
  {
    return html::Reflect<DOMString>(element, u8"type").value_or(u8"");
  }

  void HyperlinkElementUtils::Type(HTMLElement &element, DOMString value) noexcept
  {
    html::Reflect<DOMString>(element, u8"type", krys::move(value));
  }

#pragma endregion

  Maybe<Maybe<uint16>> HyperlinkElementUtils::ParsePort(DOMStringView string, DOMStringView protocol) noexcept
  {
    // https://url.spec.whatwg.org/#port-state with state override given.
    uint32 port {0};
    bool foundDigit = false;
    for (auto c : string)
    {
      // https://infra.spec.whatwg.org/#ascii-tab-or-newline
      if (c == u8'\t' || c == u8'\n' || c == u8'\r')
      {
        continue;
      }
      if (text::IsASCIIDigit(c))
      {
        port = port * 10 + static_cast<uint32>(c - u8'0');
        foundDigit = true;
        if (port > std::numeric_limits<uint16>::max())
        {
          return std::nullopt;
        }
        continue;
      }
      if (!foundDigit)
      {
        return std::nullopt;
      }
      break;
    }
    if (!foundDigit || net::IsDefaultPortForProtocol(static_cast<uint16>(port), protocol))
    {
      return Maybe<uint16>();
    }
    return Maybe<uint16>(static_cast<uint16>(port));
  }

  void HyperlinkElementUtils::UpdateHref(HTMLElement &element, const net::Url &url) noexcept
  {
    html::CEReactionsScope ceReactions;
    html::HyperlinkAlgorithms::SetHref(element, url);
  }
}
