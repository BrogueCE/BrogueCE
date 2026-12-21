#!/opt/homebrew/bin/bash

set -euo pipefail


REPO_ROOT=$(git rev-parse --show-toplevel)
TOOL_PATH="$REPO_ROOT/test/iterate_test_framework_with_llm"
cd "$TOOL_PATH"

function writeToLog() {
    echo "$1" >> "$REPO_ROOT/llm_log.txt"
}

function write_date() {
    # Mark time passing
    DATE=$(date)
    writeToLog "--------------------------------------------"
    writeToLog "$DATE"
    writeToLog "--------------------------------------------"
}

function run_prompt() {
    # writeToLog "$1"
    writeToLog "----------------------------"

    # Execute the prompt
    # OUT=$(opencode run --standalone "$1")
    OUT=$(omp --print "$1")
    writeToLog "$OUT"
}


# --------------------------------------------
function validate_random_rules() {
    write_date
    writeToLog "validate_random_rules"

    # Pick random rule IDs and validate they meet rule requirements
    RULES=$($TOOL_PATH/pick_3_random_rules.sh)
    writeToLog "$RULES"

PRMPT="OBJECTIVE
A new Brogue version has cause some rules to change, and their code references are different.  Verify that rule IDs $RULES are consistent with the new Brogue version.

REQUIREMENTS
DO NOT modify tests, DO NOT run tests.
Rules MUST describe in-game behavior in one or two natural-language sentences.
Rules MUST cite source code lines where that behavior is implemented in the game code.

OUTPUT
Update the rules if they need ajustment.  Verify the code references are correct.
"
    run_prompt "$PRMPT"
}

function delete_epmemeral_files() {
    rm -f $REPO_ROOT/test/RulesNeedImprovement.txt
    rm -f $REPO_ROOT/test/TestsNeedImprovement.txt
    rm -f $REPO_ROOT/test/RulesMissingTests.txt
    rm -f $REPO_ROOT/test/TestsMissingRules.txt

    rm -f $REPO_ROOT/prof/code-*.profraw
    rm -f coverage.profdata
    rm -f low_coverage_regions.txt
    rm -f low_coverage_citations.txt
}


# Remove partial work from last invocation
delete_epmemeral_files

# --------------------------------------------
# Gardening the test cases...
for i in {1..25}; do
    RULES=$($TOOL_PATH/count_rules.sh)
    TESTS=$($TOOL_PATH/count_tests.sh)
    echo "$RULES"
    echo "$TESTS"

    # Pick random rule IDs and validate they meet rule requirements
    validate_random_rules

    # Clean up from this iteration
    delete_epmemeral_files

done

write_date
# Commit the updates to the repo
# git add rules
# git add test
# git commit -m "Test framework iteration ${date}"

