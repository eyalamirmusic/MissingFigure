include(CPM)

CPMAddPackage(
        NAME EACPModels
        GITHUB_REPOSITORY eyalamirmusic/eacpmodels
        GIT_TAG f2691a2f87312046091bc969085c3f8edc5bbeb1 # main
        EXCLUDE_FROM_ALL YES
        OPTIONS
            "EACP_MODELS_ENABLE_EXAMPLES OFF"
            "EACP_MODELS_ENABLE_TESTS OFF"
            "EACP_MODELS_BUILD_RENDER OFF")
