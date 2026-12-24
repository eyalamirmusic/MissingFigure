include(CPM)

CPMAddPackage(
        NAME eacp
        GITHUB_REPOSITORY eyalamirmusic/eacp
        GIT_TAG 40475a94c6960ccd58cb2781ceedc66c9632e8ab # develop
        EXCLUDE_FROM_ALL YES
        OPTIONS
            "EACP_BUILD_WEBVIEW OFF")
