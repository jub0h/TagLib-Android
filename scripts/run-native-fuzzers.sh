#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
repo_root="$(cd -- "$script_dir/.." && pwd)"
build_dir="${TAGLIB_ANDROID_FUZZ_BUILD_DIR:-${RUNNER_TEMP:-${TMPDIR:-/tmp}}/taglib-android-native-fuzz}"
build_jobs="${TAGLIB_ANDROID_FUZZ_BUILD_JOBS:-2}"
fuzz_runs="${TAGLIB_ANDROID_FUZZ_RUNS:-1000}"
max_total_time="${TAGLIB_ANDROID_FUZZ_MAX_TOTAL_TIME:-60}"
max_len="${TAGLIB_ANDROID_FUZZ_MAX_LEN:-1048576}"
fuzz_timeout="${TAGLIB_ANDROID_FUZZ_TIMEOUT:-5}"
rss_limit_mb="${TAGLIB_ANDROID_FUZZ_RSS_LIMIT_MB:-2048}"
base_seed="${TAGLIB_ANDROID_FUZZ_SEED:-419505}"
export ASAN_OPTIONS="${ASAN_OPTIONS:+${ASAN_OPTIONS}:}abort_on_error=1:detect_leaks=1"
export UBSAN_OPTIONS="${UBSAN_OPTIONS:+${UBSAN_OPTIONS}:}halt_on_error=1:print_stacktrace=1"
c_compiler="${TAGLIB_ANDROID_NATIVE_C_COMPILER:-clang}"
cxx_compiler="${TAGLIB_ANDROID_NATIVE_CXX_COMPILER:-clang++}"

require_positive_integer() {
    local name="$1"
    local value="$2"
    if [[ ! "$value" =~ ^[1-9][0-9]*$ ]]; then
        printf 'Invalid positive integer for %s: %s\n' "$name" "$value" >&2
        exit 2
    fi
}

for setting in \
    TAGLIB_ANDROID_FUZZ_BUILD_JOBS \
    TAGLIB_ANDROID_FUZZ_RUNS \
    TAGLIB_ANDROID_FUZZ_MAX_TOTAL_TIME \
    TAGLIB_ANDROID_FUZZ_MAX_LEN \
    TAGLIB_ANDROID_FUZZ_TIMEOUT \
    TAGLIB_ANDROID_FUZZ_RSS_LIMIT_MB \
    TAGLIB_ANDROID_FUZZ_SEED; do
    case "$setting" in
        TAGLIB_ANDROID_FUZZ_BUILD_JOBS) value="$build_jobs" ;;
        TAGLIB_ANDROID_FUZZ_RUNS) value="$fuzz_runs" ;;
        TAGLIB_ANDROID_FUZZ_MAX_TOTAL_TIME) value="$max_total_time" ;;
        TAGLIB_ANDROID_FUZZ_MAX_LEN) value="$max_len" ;;
        TAGLIB_ANDROID_FUZZ_TIMEOUT) value="$fuzz_timeout" ;;
        TAGLIB_ANDROID_FUZZ_RSS_LIMIT_MB) value="$rss_limit_mb" ;;
        TAGLIB_ANDROID_FUZZ_SEED) value="$base_seed" ;;
    esac
    require_positive_integer "$setting" "$value"
done
base_seed=$((10#$base_seed))

if (( base_seed > 2147483630 )); then
    printf 'TAGLIB_ANDROID_FUZZ_SEED is too large for the campaign seed range.\n' >&2
    exit 2
fi

for tool in cmake ninja python3 sha256sum "$c_compiler" "$cxx_compiler"; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        printf 'Required native fuzz tool was not found: %s\n' "$tool" >&2
        exit 1
    fi
done

campaign_report="$build_dir/campaign-report"
working_corpus_root="$build_dir/working-corpus"
rm -rf "$campaign_report" "$working_corpus_root"
mkdir -p "$campaign_report" "$working_corpus_root"

metadata="$campaign_report/run-metadata.txt"
{
    printf 'Repository: %s\n' "$repo_root"
    printf 'Git revision: '
    git -C "$repo_root" rev-parse HEAD
    printf '\nCMake:\n'
    cmake --version
    printf '\nNinja:\n'
    ninja --version
    printf '\nPython:\n'
    python3 --version
    printf '\nC compiler:\n'
    "$c_compiler" --version
    printf '\nC++ compiler:\n'
    "$cxx_compiler" --version
    printf '\nCampaign configuration:\n'
    printf 'runs_per_target=%s\n' "$fuzz_runs"
    printf 'max_total_time_seconds=%s\n' "$max_total_time"
    printf 'max_generated_input_bytes=%s\n' "$max_len"
    printf 'per_input_timeout_seconds=%s\n' "$fuzz_timeout"
    printf 'rss_limit_mb=%s\n' "$rss_limit_mb"
    printf 'base_libfuzzer_seed=%s\n' "$base_seed"
    printf 'asan_ubsan=enabled\n'
    printf 'ASAN_OPTIONS=%s\n' "$ASAN_OPTIONS"
    printf 'UBSAN_OPTIONS=%s\n' "$UBSAN_OPTIONS"
} > "$metadata"

cmake -S "$repo_root/tests/native" -B "$build_dir" -G Ninja \
    -DCMAKE_C_COMPILER="$c_compiler" \
    -DCMAKE_CXX_COMPILER="$cxx_compiler" \
    -DTAGLIB_ANDROID_ENABLE_SANITIZERS=ON \
    -DTAGLIB_ANDROID_BUILD_FUZZERS=ON \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo

fuzz_targets=(
    taglib_id3_fuzzer
    taglib_flac_fuzzer
    taglib_ogg_fuzzer
    taglib_ogg_flac_fuzzer
    taglib_ogg_opus_fuzzer
    taglib_ogg_speex_fuzzer
    taglib_mp4_fuzzer
    taglib_ape_fuzzer
    taglib_asf_fuzzer
    taglib_wav_fuzzer
    taglib_aiff_fuzzer
    taglib_dsdiff_fuzzer
    taglib_matroska_fuzzer
    taglib_stream_fault_fuzzer
    taglib_api_sequence_fuzzer
)

cmake --build "$build_dir" --parallel "$build_jobs" --target "${fuzz_targets[@]}"

corpus_root="$build_dir/corpus"
fuzz_seed_root="$build_dir/fuzz-seeds"
fixture_path_file="$build_dir/taglib-test-data-dir.txt"
if [[ ! -s "$fixture_path_file" ]]; then
    printf 'CMake did not publish the pinned TagLib fixture directory.\n' >&2
    exit 1
fi
taglib_fixture_root="$(<"$fixture_path_file")"
if [[ ! -d "$taglib_fixture_root" ]]; then
    printf 'Pinned TagLib test fixtures were not found: %s\n' "$taglib_fixture_root" >&2
    exit 1
fi
python3 "$repo_root/tests/native/generate_corpus.py" "$corpus_root" "$taglib_fixture_root"

# Flatten the deterministic seed tree for cross-format stream and API campaigns.
all_seed_dir="$fuzz_seed_root/all-formats"
mkdir -p "$all_seed_dir"
while IFS= read -r -d '' seed_file; do
    relative_path="${seed_file#"$fuzz_seed_root"/}"
    flattened_name="${relative_path//\//__}"
    cp "$seed_file" "$all_seed_dir/$flattened_name"
done < <(find "$fuzz_seed_root" -mindepth 2 -type f -not -path "$all_seed_dir/*" -print0 | sort -z)

failures=0
campaign_index=0

run_campaign() {
    local target_name="$1"
    local seed_directory_name="$2"
    local seed_value=$((base_seed + campaign_index))
    local executable="$build_dir/$target_name"
    local source_seed_dir="$fuzz_seed_root/$seed_directory_name"
    local target_report="$campaign_report/$target_name"
    local target_corpus="$working_corpus_root/$target_name"
    local artifact_directory="$target_report/artifacts"
    local target_log="$target_report/campaign.log"
    local target_metadata="$target_report/metadata.txt"
    local seed_count
    local status

    campaign_index=$((campaign_index + 1))
    mkdir -p "$artifact_directory"

    if [[ ! -x "$executable" ]]; then
        printf 'Missing fuzz executable: %s\n' "$executable" | tee "$target_log"
        failures=1
        return
    fi
    if [[ ! -d "$source_seed_dir" ]]; then
        printf 'Missing seed corpus: %s\n' "$source_seed_dir" | tee "$target_log"
        failures=1
        return
    fi

    rm -rf "$target_corpus"
    mkdir -p "$target_corpus"
    cp -a "$source_seed_dir/." "$target_corpus/"
    seed_count="$(find "$target_corpus" -type f | wc -l | tr -d ' ')"
    if [[ "$seed_count" == "0" ]]; then
        printf 'Empty seed corpus: %s\n' "$source_seed_dir" | tee "$target_log"
        failures=1
        return
    fi

    local -a args=(
        "$executable"
        "$target_corpus"
        "-runs=$fuzz_runs"
        "-max_total_time=$max_total_time"
        "-seed=$seed_value"
        "-max_len=$max_len"
        "-timeout=$fuzz_timeout"
        "-rss_limit_mb=$rss_limit_mb"
        "-artifact_prefix=$artifact_directory/"
        "-print_final_stats=1"
    )

    {
        printf 'target=%s\n' "$target_name"
        printf 'source_seed_directory=%s\n' "$source_seed_dir"
        printf 'seed_count=%s\n' "$seed_count"
        printf 'libfuzzer_seed=%s\n' "$seed_value"
        printf 'runs=%s\n' "$fuzz_runs"
        printf 'max_total_time_seconds=%s\n' "$max_total_time"
        printf 'max_generated_input_bytes=%s\n' "$max_len"
        printf 'per_input_timeout_seconds=%s\n' "$fuzz_timeout"
        printf 'rss_limit_mb=%s\n' "$rss_limit_mb"
        printf 'asan_ubsan=enabled\n'
        printf 'ASAN_OPTIONS=%s\n' "$ASAN_OPTIONS"
        printf 'UBSAN_OPTIONS=%s\n' "$UBSAN_OPTIONS"
        printf 'corpus_sha256:\n'
        (cd "$target_corpus" && find . -type f -print0 | sort -z | xargs -0 sha256sum)
        printf 'command:'
        printf ' %q' "${args[@]}"
        printf '\n'
    } > "$target_metadata"

    printf '\n=== Fuzz campaign: %s (seed %s, %s corpus seeds) ===\n' \
        "$target_name" "$seed_value" "$seed_count"
    cat "$target_metadata"

    set +e
    "${args[@]}" > "$target_log" 2>&1
    status=$?
    set -e

    cat "$target_log"
    printf 'exit_status=%s\n' "$status" >> "$target_metadata"
    if (( status != 0 )); then
        printf 'FAILED %s (exit %s)\n' "$target_name" "$status" | tee -a "$campaign_report/summary.txt"
        failures=1
    else
        printf 'PASSED %s\n' "$target_name" | tee -a "$campaign_report/summary.txt"
    fi
}

# Each parser family gets its own deterministic corpus and libFuzzer seed.
run_campaign taglib_id3_fuzzer id3
run_campaign taglib_flac_fuzzer flac
run_campaign taglib_ogg_fuzzer ogg
run_campaign taglib_ogg_flac_fuzzer ogg-flac
run_campaign taglib_ogg_opus_fuzzer ogg-opus
run_campaign taglib_ogg_speex_fuzzer ogg-speex
run_campaign taglib_mp4_fuzzer mp4
run_campaign taglib_ape_fuzzer ape
run_campaign taglib_asf_fuzzer asf
run_campaign taglib_wav_fuzzer wav
run_campaign taglib_aiff_fuzzer aiff
run_campaign taglib_dsdiff_fuzzer dsdiff
run_campaign taglib_matroska_fuzzer matroska
run_campaign taglib_stream_fault_fuzzer all-formats
run_campaign taglib_api_sequence_fuzzer all-formats

if (( failures != 0 )); then
    printf '\nOne or more fuzz campaigns failed. See %s for logs and crash artifacts.\n' \
        "$campaign_report" >&2
    exit 1
fi

printf '\nAll bounded fuzz campaigns passed. Reports: %s\n' "$campaign_report"
