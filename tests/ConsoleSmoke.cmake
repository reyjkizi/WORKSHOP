# Execute the real console entry point in a fresh, isolated directory.
if(NOT DEFINED GAME OR NOT DEFINED TEST_DIR)
    message(FATAL_ERROR "GAME and TEST_DIR are required")
endif()
file(MAKE_DIRECTORY "${TEST_DIR}")
file(REMOVE "${TEST_DIR}/workshop.save" "${TEST_DIR}/workshop.lang")

function(run_game name input)
    file(WRITE "${TEST_DIR}/${name}.in" "${input}")
    execute_process(
        COMMAND "${GAME}"
        WORKING_DIRECTORY "${TEST_DIR}"
        INPUT_FILE "${TEST_DIR}/${name}.in"
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error
        RESULT_VARIABLE result
        ENCODING UTF-8
        TIMEOUT 10
    )
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "${name}: exit ${result}: ${error}")
    endif()
    set(OUTPUT "${output}" PARENT_SCOPE)
endfunction()

function(expect fragment)
    string(FIND "${OUTPUT}" "${fragment}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Expected console output: ${fragment}\n${OUTPUT}")
    endif()
endfunction()

# Buy confirmation (cancel, then confirm), repair, switch to Russian, save.
run_game(first "3\n2\n1\n0\n3\n2\n1\n1\n4\n1\n8\n2\n1\n6\n0\n")
expect("Cash after purchase: 820")
expect("Cash: 1240")
expect("Язык: русский.")
expect("Wi-Fi роутер")
expect("Игра сохранена.")
file(READ "${TEST_DIR}/workshop.save" saved)
if(NOT saved MATCHES "^WORKSHOP 1[\r\n]+1 3 1240")
    message(FATAL_ERROR "Unexpected save state: ${saved}")
endif()

# Restart in Russian; load the English-keyed save, change language, cancel and confirm reset.
run_game(second "7\n8\n1\n9\n0\n9\n1\n0\n")
expect("WORKSHOP / РЕМОНТ ЭЛЕКТРОНИКИ")
expect("Игра загружена.")
expect("Баланс: 1240")
expect("Language: English.")
expect("Cash: 1240")
expect("New game started.")
expect("Cash: 900")

# Preference survives a restart and a new game doesn't erase the save.
run_game(third "7\n0\n")
expect("WORKSHOP / ELECTRONICS REPAIR")
expect("Game loaded.")
expect("Cash: 1240")

file(REMOVE_RECURSE "${TEST_DIR}")
