cmake_minimum_required(VERSION 3.10)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${BIN_HOME}/Test")
if(KAI_NETWORKING)
    set(core_libs ConsoleLib Executor Core SigmaLang PiNetLang PiLang RhoLang TauLang)
    set(langs Tau Rho Pi Sigma PiNet)
else()
    set(core_libs ConsoleLib Executor Core SigmaLang PiNetLang PiLang RhoLang)
    set(langs Rho Pi Sigma PiNet)
endif()

macro(build_lang_test lang)
endmacro()
message(STATUS "GOOGLETESTDIR - ${CMAKE_BINARY_DIR}/googletest")
foreach (lang ${langs})
    project(Test${lang})
    set(testName Test${lang})
    message(STATUS "--- building unit tests for ${testName} ---")
    set(home ${TEST_HOME}/Language/Test${lang})
    set(source_path ${home})
    set(header_path ${home}/Include)
    set(script_path ${TEST_HOME}/Language/Test${lang}/Scripts/)
    string(TOLOWER ${lang} ext)
    # PiNet is a rule over Pi continuations, not a Language of its own, so
    # its tests run with Pi selected.
    set(lang_enum ${lang})
    if(lang STREQUAL "PiNet")
        set(lang_enum Pi)
    endif()
    
    # Special handling for Rho language tests to deal with duplicates
    if(lang STREQUAL "Rho")
        # Include only the specific files we want for Rho tests
        set(sources
            ${source_path}/SemicolonSyntaxTests.cpp
            ${source_path}/TestForLoopSemicolons.cpp
            ${source_path}/TypeTest.cpp
            ${source_path}/SimpleDirectTest.cpp
            ${source_path}/DirectBinaryOpTest.cpp         # Re-enabled after fixing dup + pattern issue
            ${source_path}/AdditionalBinaryOpTests.cpp    # Re-enabling Binary Op Tests (Fixed)
            ${source_path}/AdvancedBinaryOpTests.cpp      # Re-enabling Advanced Binary Op Tests (Fixed)
            ${source_path}/AdditionalRhoTests.cpp
            ${source_path}/DiagnoseTestLang.cpp
            ${source_path}/MinimalTest.cpp
            ${source_path}/RhoPiFix.cpp
            ${source_path}/TestDoWhile.cpp                # Re-enabling TestDoWhile tests
            ${source_path}/ExtendedBinaryOpTests.cpp      # Adding extended binary op tests
            ${source_path}/BasicTest.cpp                  # Adding basic tests
            ${source_path}/BasicTests.cpp                 # Adding more basic tests
            ${source_path}/RhoAssertTest.cpp              # Adding assert tests
            ${source_path}/PiAssertInRhoTest.cpp          # Adding Pi assert in Rho tests
            ${source_path}/Simple20Plus20Test.cpp         # Adding simple 20+20 test
            ${source_path}/SimpleTest.cpp                 # Adding simple test
            ${source_path}/ForLoopTests.cpp               # Adding for loop tests
            ${source_path}/SimpleForLoopTests.cpp          # Simplified for loop tests
            ${source_path}/RhoBacktickShellTests.cpp      # Backtick shell command tests
            ${source_path}/RhoBacktickAdvancedTests.cpp   # Advanced backtick shell tests
            ${source_path}/RhoBacktickComplexTests.cpp    # Complex backtick tests
            ${source_path}/RhoBacktickComplexTests2.cpp   # More complex backtick tests
            ${source_path}/ExtendedRhoTests.cpp           # Added 20 new test cases for Rho
            ${source_path}/RhoAdvancedOperationsTests.cpp  # Advanced operations tests
            ${source_path}/RhoControlStructuresTests.cpp   # Control structures tests
            ${source_path}/RhoControlStructuresTestsFixed.cpp   # Fixed control structure tests
            ${source_path}/RhoControlStructuresTestsFixed2.cpp  # Fixed with Structure::Program
            ${source_path}/RhoControlStructuresTestsFixed3.cpp  # Fixed version using proper base class
            ${source_path}/RhoControlTestsProperlyFixed.cpp     # Properly fixed control tests
            ${source_path}/RhoMoreControlFixedTests.cpp         # More fixed control structure tests
            ${source_path}/RhoBreakContinueTests.cpp            # Comprehensive break and continue tests
            ${source_path}/RhoElseIfWorkaround.cpp              # Workaround for else-if issues
            ${source_path}/RhoFunctionAndScopeTests.cpp    # Function and scope tests
            ${source_path}/RhoAdvancedDataTests.cpp        # Advanced data structure tests
            ${source_path}/RhoDemo.cpp                    # Demo runner for showcasing features
            # New Rho tests added
            ${source_path}/RhoPatternMatchingTests.cpp     # Pattern matching tests
            ${source_path}/RhoLambdaTests.cpp              # Lambda expression tests
            ${source_path}/RhoErrorHandlingTests.cpp       # Error handling tests
            ${source_path}/RhoGeneratorTests.cpp           # Generator and lazy evaluation tests
            ${source_path}/RhoPiBlockTests.cpp             # Pi block syntax tests (20 tests)
            ${source_path}/SimplePiBlockTest.cpp           # Simple pi block tests
            ${source_path}/SimplePiBlockDebugTest.cpp      # Debug pi block tests
            ${source_path}/DirectRhoTest.cpp               # Direct Rho execution tests
            ${source_path}/RhoControlFlowFixed.cpp         # Fixed control flow tests
            ${source_path}/RhoFunctionAndScopeTestsFixed.cpp # Fixed function and scope tests
            ${source_path}/RhoLambdaTestsFixed.cpp         # Fixed lambda tests
            ${source_path}/SimpleFunctionDebug.cpp         # Debug function execution
            ${source_path}/RhoFunctionTestsWorking.cpp     # Working function tests
            ${source_path}/RhoFunctionTestsFixed.cpp       # Fixed function tests
            ${source_path}/RhoRecursionDebug.cpp           # Debug recursion issues
            ${source_path}/RhoRecursionTracingTest.cpp     # Comprehensive recursion tracing tests
            ${source_path}/RhoRecursionAnalysis.cpp        # Deep recursion analysis
            ${source_path}/RhoRecursionSimpleDebug.cpp      # Simple recursion debugging
            ${source_path}/RhoReturnExpressionTest.cpp      # Return expression analysis
            ${source_path}/RhoRecursionFixTest.cpp          # Recursion fix tests
            ${source_path}/RhoRecursionDebugSpecific.cpp    # Specific recursion debugging
            ${source_path}/RhoElseBranchRecursionTest.cpp   # Else branch recursion test
            ${source_path}/RhoElseDebugTrace.cpp            # Else branch debug trace
            ${source_path}/RhoExtraReturnTest.cpp           # Extra return test
            ${source_path}/RhoRecursionElseDebug.cpp        # Recursion else debug
            ${source_path}/RhoElseMinimalDebug.cpp          # Minimal else debug
            ${source_path}/RhoNoAutoReturnTest.cpp          # No auto return test
            ${source_path}/RhoElseRecursionTrace.cpp        # Else recursion trace
            ${source_path}/RhoIfElseInlineTest.cpp          # If else inline test
            ${source_path}/RhoElseIntermediateVarTest.cpp   # Else intermediate var test
            ${source_path}/RhoRecursionConsistencyTest.cpp  # Recursion consistency test
            ${source_path}/SimpleFunctionCall.cpp           # Simple function call debug
            ${source_path}/VerySimpleTest.cpp               # Very simple execution test
            ${source_path}/RhoScriptBasedTests.cpp          # Script-based tests
            ${source_path}/RhoAdvancedContinuationTests.cpp # Advanced continuation tests
            ${source_path}/RhoAdvancedTests.cpp            # 20 new advanced tests
            ${source_path}/RhoComprehensiveTests.cpp       # 100 comprehensive tests
            ${source_path}/RhoIterationComprehensiveTests.cpp  # 50 comprehensive iteration tests for stability
            ${source_path}/RhoAllIterationMethodsTest.cpp  # 75 tests covering ALL Rho iteration methods
            # ${source_path}/TestElseIf.cpp                  # Test else-if syntax - removed, verified functionality
            # New tests for our fixes
            ${source_path}/PrintFunctionTest.cpp            # Test print as built-in operation
            ${source_path}/WhileLoopTest.cpp                # Test while loop fixes
            ${source_path}/DoWhileLoopTest.cpp              # Test do-while loop fixes
            ${source_path}/ForEachLoopTest.cpp              # Test foreach loop implementation
            ${source_path}/MixedLanguageTest.cpp            # Test Pi/Rho interop
            ${source_path}/FunctionSyntaxTest.cpp           # Test function syntax standardization
            ${source_path}/AssertSyntaxTest.cpp             # Test assert syntax simplification
            ${source_path}/RhoBraceBlockSyntaxTests.cpp     # Braces are literals/interop only, not block delimiters
            ${source_path}/SimpleStatementTest.cpp           # Test simple statements
            ${source_path}/ExpressionProgramParityTest.cpp   # Ensure 1+2 behaves the same as expression and program
            ${source_path}/ListAtTest.cpp                    # xs.at(i), on literals too; [1, 2][0] is an error
            ${source_path}/RhoSemanticsTest.cpp              # +=, short-circuit && and ||, escapes, a leading sign
            ${source_path}/SimpleFunctionTest.cpp            # Test simple function calls
            ${source_path}/FunctionScopeTest.cpp             # Test function scope in loops
            ${source_path}/DebugFunctionInLoop.cpp           # Debug function calls in loops
            ${source_path}/SimpleForLoopTest.cpp             # Test simple for loops
            ${source_path}/SimpleContinueTest.cpp            # Test continue statement
            ${source_path}/ModuloTest.cpp                    # Test modulo operator
            ${source_path}/ContinuationMobilityDemoScriptTest.cpp # Single-file Rho demo smoke test
            ${source_path}/SimpleDoWhileContinueTest.cpp     # Test do-while continue
            ${source_path}/ExtensiveContainerTests.cpp       # Extensive container tests
            ${source_path}/AdvancedForLoopTests.cpp          # Advanced for loop tests
            ${source_path}/RhoVeryComplexTests.cpp           # Complex nested Rho/Pi integration tests
            ${source_path}/RhoTranslatorReuseAndNovelTests.cpp # Regression coverage for the translator-reuse bug (a=2, a+4) plus new sequential-session tests
            ${source_path}/RhoEarlyReturnInLoopTests.cpp   # Early return inside an if, in a function called from a loop body
        )
    elseif(lang STREQUAL "Pi")
        # Explicitly list Pi tests to avoid including unwanted files
        set(sources
            ${source_path}/PiBinaryOpTests.cpp   # Re-enabled with simplified implementation
            ${source_path}/SimpleTest.cpp
            ${source_path}/BasicTest.cpp
            ${source_path}/TestPi.cpp
            ${source_path}/ArrayOpTest.cpp
            ${source_path}/PiAssertTest.cpp
            ${source_path}/StandalonePiTest.cpp
            ${source_path}/ExtendedPiTests.cpp   # Added 20 new test cases for Pi
            ${source_path}/AdvancedPiTests.cpp   # Added 20 more advanced test cases for Pi
            ${source_path}/TestPiLabels.cpp      # Test for label operations
            # New Pi tests added
            ${source_path}/PiStackManipulationTests.cpp     # Stack manipulation tests
            ${source_path}/PiControlFlowTests.cpp           # Control flow tests
            ${source_path}/PiForLoopTests.cpp               # Simplified for loop tests
            ${source_path}/PiBacktickShellTests.cpp         # Backtick shell command tests
            ${source_path}/PiBacktickAdvancedTests.cpp      # Advanced backtick shell tests
            ${source_path}/PiBacktickNestedTests.cpp        # Nested backtick tests
            ${source_path}/PiBacktickComplexTests.cpp       # Complex backtick tests
            ${source_path}/PiBacktickComplexTests2.cpp      # More complex backtick tests
            ${source_path}/PiStringOperationsTests.cpp      # String operation tests
            ${source_path}/PiMathOperationsTests.cpp        # Mathematical operation tests
            ${source_path}/PiMinMaxTests.cpp                # Min/Max operation tests
            ${source_path}/PiMinMaxSimpleTests.cpp          # Simple Min/Max tests without TestLangCommon
            ${source_path}/PiMathStandaloneTest.cpp         # Math tests without TestLangCommon
            ${source_path}/PiAdvancedContinuationTests.cpp  # Advanced continuation tests
            ${source_path}/PiAdvancedControlFlowTests.cpp   # Advanced control flow tests
            ${source_path}/PiContinuationOperatorTests.cpp  # Continuation operator tests (|, &, !)
            ${source_path}/PiSuspendResumeReplaceTests.cpp  # Suspend (&), Resume (...), Replace (!) tests
            ${source_path}/PiTailRecursionTests.cpp         # Focused tail recursion tests using ! (Replace)
            ${source_path}/PiComprehensiveTests.cpp         # 50 comprehensive Pi tests covering Resume, Replace, loops, nesting
            ${source_path}/PiAdvancedTests.cpp              # 100 advanced Pi tests: recursion, mutual recursion, tail recursion, nested calls
            ${source_path}/PiVeryComplexTests.cpp           # Complex continuation and loop tests
            ${source_path}/PiAdditionalOperationsTests.cpp  # 50 arithmetic/comparison/boolean/stack/float/string tests
            ${source_path}/PiExtendedOperationsTests.cpp    # 100 more arithmetic/comparison/boolean/min-max/stack/compound/float/string tests
            ${source_path}/PiAbsOperationTests.cpp          # Tests for the abs (absolute value) operation
            # Previously-disabled larger suites, re-enabled:
            ${source_path}/TestPiAdvanced.cpp               # String/array/map advanced Pi tests
            ${source_path}/TestPiAdvanced2.cpp              # Variable, continuation and control-flow tests
            ${source_path}/TestPiParser.cpp                 # Direct PiLexer/PiParser unit tests
            ${source_path}/TutorialTest.cpp                 # Pi tutorial example smoke tests
            ${source_path}/PiNovelTests.cpp                 # New sequential-session, chained-arithmetic and string novel tests
            ${source_path}/PiCenturyTests.cpp                # 100 more tests: arithmetic, comparisons, boolean logic, min/max, abs, stack ops, floats, strings, compound expressions
            ${source_path}/PiCenturyTests2.cpp               # 50 more tests: if/ife/while control flow, nested control flow, extended arithmetic/comparison/boolean edge cases
        )
    elseif(lang STREQUAL "Tau")
        # Explicitly list Tau tests including our new network connection tests
        set(sources
            ${source_path}/TestTau.cpp
            ${source_path}/TauNamespaceTests.cpp
            ${source_path}/TauClassTests.cpp
            ${source_path}/TauCodeGenTests.cpp
            ${source_path}/NetworkConnectionTests.cpp
            ${source_path}/TauAdvancedTypeTests.cpp        # Advanced type system tests
            ${source_path}/TauCodeGenerationTests.cpp      # Code generation tests
            ${source_path}/TauGenerateStructTests.cpp      # Struct generation tests
            ${source_path}/TauSeparateGenerationTests.cpp  # Tests for separated proxy/agent generation
            # New Tau tests added
            ${source_path}/TauTemplateTests.cpp            # Template and generic programming tests
            ${source_path}/TauAsyncTests.cpp               # Async/await functionality tests
            ${source_path}/TauInterfaceTests.cpp           # Interface and contract tests
            ${source_path}/TauAttributeTests.cpp           # Attribute and metadata tests
            ${source_path}/ChatP2PConsoleTest.cpp          # P2P Chat console integration test
            ${source_path}/TauProxyAgentCommunicationTest.cpp  # Complete proxy/agent communication test
            ${source_path}/TauEdgeCaseTests.cpp            # Comprehensive edge case tests
            ${source_path}/TauStressTests.cpp              # Performance and stress tests
            ${source_path}/TauCodeGenerationExtensiveTests.cpp  # Extensive code generation tests
            ${source_path}/TauComprehensiveTests.cpp       # 100 comprehensive tests covering all Tau features
            ${source_path}/TauFutureProxyTests.cpp         # 50 Future<T> proxy->method pattern tests
            ${source_path}/TauVeryComplexTests.cpp         # Complex nested Tau proxy/agent generation tests
            ${source_path}/TauNodeRoundTripAndFutureTests.cpp  # 100 tests: 1-50 node round trips, continuations, classes with futures, futures over the network
            ${source_path}/TauFutureArgumentCodeGenTests.cpp   # Regression: Future<T> parameters must generate resolve-before-send / rebuild-on-receive code, not naive pass-through
            ${source_path}/TauCenturyTests.cpp                 # 50 more tests: realistic domain services, type coverage, inheritance, enums, composed files, malformed-input rejection
            ${source_path}/TauCenturyTests2.cpp                # 50 more tests: Proxy/Agent naming, struct exclusion, event handler codegen, agent dispatch pattern, further malformed-input and composed-IDL tests
        )
    else()
        # For other languages, use the standard approach
        file(GLOB_RECURSE sources ${source_path}/*.cpp)
        # Exclude backups and old_backups directories
        list(FILTER sources EXCLUDE REGEX ".*/backups/.*")
        list(FILTER sources EXCLUDE REGEX ".*/old_backups/.*")
    endif()
    
    # Common source files for all language tests
    list(APPEND sources ${TEST_HOME}/Language/TestLangCommon.cpp)
    list(APPEND sources ${TEST_HOME}/Common/TestCommon.cpp)
    list(APPEND sources ${TEST_HOME}/Common/MyTestStruct.cpp)
    
    file(GLOB_RECURSE headers ${header_path}/*.h)
    file(GLOB_RECURSE scripts ${script_path}/*.${ext})
    include_directories(${header_path})
    include_directories(${TEST_HOME}/Include)
    include_directories(${CMAKE_SOURCE_DIR}/Include)
    include_directories(${CMAKE_SOURCE_DIR}/..)
    enable_testing()
    
    message(STATUS ">>>> SOURCES for ${testName}: ${sources} <<<<")
    
    add_executable(${testName} ${sources} "${TEST_HOME}/Source/Main.cpp")
    target_link_libraries(${testName} ${core_libs} ${GTEST_BOTH_LIBRARIES} ${Boost_LIBRARIES})

    # ExecuteContinuationInline (KAI/Executor) implements Pi's `if`/`ife`
    # continuation dispatch via a recursive C++ lambda: every Pi-level
    # function call reached through it costs several native stack frames
    # (Object/Pointer<Continuation> smart-pointer machinery, a ScopeGuard,
    # try/catch), not one. Windows' default 1MB thread stack overflows at
    # only ~50-100 levels of Pi recursion because of that multiplier (see
    # PiAdvancedTests.ExtremeRecursiveSum, which segfaults at depth 100).
    # Give the test binaries headroom until that recursion is made
    # iterative; this is a mitigation; it doesn't fix the underlying
    # per-call stack cost.
    if(WIN32)
        # clang's driver misparses a bare "/STACK:16777216" as a file path
        # (leading "/" looks like an absolute path on Windows) and refuses
        # to link ("no such file or directory"). -Xlinker forces it straight
        # through to lld-link/link.exe unchanged; MSVC's cl.exe accepts the
        # same spelling directly, so this works for both toolchains.
        target_link_options(${testName} PRIVATE -Xlinker /STACK:16777216)
    endif()

    include(GoogleTest)
    
    # Try to discover tests if the module is available
    if(COMMAND gtest_discover_tests)
        gtest_discover_tests(${testName})
    endif()
    
    source_group("Scripts" FILES ${scripts} )
    target_compile_definitions(${testName} PRIVATE
        KAI_SCRIPT_ROOT=${script_path}
        KAI_LANG_ROOT=${home}
        KAI_LANG_NAME=${lang_enum}
        KAI_LANG_EXT=.${ext}
    )
endforeach()

# Add multi-language integration tests as a separate executable
# TODO: Fix API compatibility issues before enabling
# project(MultiLanguageIntegrationTests)
# set(integration_sources
#     MultiLanguageIntegrationTests.cpp
#     TestLangCommon.cpp
#     ${TEST_HOME}/Common/TestCommon.cpp
#     ${TEST_HOME}/Common/MyTestStruct.cpp
#     ${TEST_HOME}/Source/Main.cpp
# )
#
# add_executable(MultiLanguageIntegrationTests ${integration_sources})
# target_link_libraries(MultiLanguageIntegrationTests ${core_libs} ${GTEST_BOTH_LIBRARIES} ${Boost_LIBRARIES})
# include_directories(${TEST_HOME}/Include)
# include_directories(${CMAKE_SOURCE_DIR}/Include)
#
# if(COMMAND gtest_discover_tests)
#     gtest_discover_tests(MultiLanguageIntegrationTests)
# endif()
