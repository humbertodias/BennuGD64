# nlohmann_json for the editor tools (bgdi-dap, bgdc-lsp). The version is pinned in versions.env.
find_package (nlohmann_json 3.11 QUIET)
if (NOT TARGET nlohmann_json::nlohmann_json)
  include (FetchContent)
  if (POLICY CMP0135)
    cmake_policy (SET CMP0135 NEW)
  endif ()
  FetchContent_Declare (nlohmann_json
    URL "https://github.com/nlohmann/json/releases/download/v${BENNUGD_PIN_NLOHMANN_JSON_VERSION}/json.tar.xz"
    URL_HASH "SHA256=${BENNUGD_PIN_NLOHMANN_JSON_SHA256}")
  FetchContent_MakeAvailable (nlohmann_json)
endif ()
