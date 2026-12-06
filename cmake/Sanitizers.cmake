function(enable_project_sanitizers target)
  if(NOT ENABLE_SANITIZERS)
    return()
  endif()

  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    target_compile_options(${target} PRIVATE
      -fsanitize=address,undefined
      -fno-omit-frame-pointer
    )

    get_target_property(target_type ${target} TYPE)

    if(NOT target_type STREQUAL "STATIC_LIBRARY")
      target_link_options(${target} PRIVATE
        -fsanitize=address,undefined
      )
    endif()
  else()
    message(WARNING
      "AddressSanitizer and UndefinedBehaviorSanitizer "
      "are not configured for this compiler."
    )
  endif()
endfunction()
