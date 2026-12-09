#include "vh/feature_gate.hpp"
#include "vh/firmware.hpp"
#include "vh/module_manifest.hpp"
#include "vh/runtime.hpp"
#include "vh/sha256.hpp"
#include "vh/stream_hash.hpp"

#include <algorithm>
#include <cstdint>

#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
int failures = 0;

void expect(bool condition, std::string_view name) {
    if (!condition) {
        std::cerr << "FAIL: " << name << '\n';
        ++failures;
    }
}
}

int main() {
    using vh::Feature;
    using vh::FirmwareVersion;
    using vh::RuntimeState;
    using vh::TransitionCode;

    const auto target = FirmwareVersion::parse("14.2");
    expect(target.has_value(), "parse target version");
    expect(target && vh::is_initial_target(*target), "recognize exact target");

    expect(!FirmwareVersion::parse("14"), "reject missing minor");
    expect(!FirmwareVersion::parse("14."), "reject empty minor");
    expect(!FirmwareVersion::parse(".2"), "reject empty major");
    expect(!FirmwareVersion::parse("14.2.1"), "reject extra component");
    expect(!FirmwareVersion::parse("14.x"), "reject non-numeric minor");
    expect(!FirmwareVersion::parse(" 14.2"), "reject leading whitespace");
    expect(!FirmwareVersion::parse("14.2 "), "reject trailing whitespace");
    expect(!FirmwareVersion::parse("999999.2"), "reject overflow");

    const auto wrong = FirmwareVersion::parse("13.0");
    expect(wrong && !vh::is_initial_target(*wrong), "reject other firmware");

    if (target) {
        const auto diagnostics = vh::evaluate_feature(Feature::Diagnostics, *target, false);
        expect(diagnostics.allowed, "read-only diagnostics allowed");

        for (const auto feature : {Feature::FtpServer, Feature::RemotePackageInstall,
                                   Feature::BinLoader, Feature::Klog,
                                   Feature::PluginLoader, Feature::KernelPatches}) {
            const auto* descriptor = vh::feature_descriptor(feature);
            expect(descriptor != nullptr, "runtime feature has catalog entry");
            expect(descriptor && !descriptor->enabled_by_default,
                   "runtime feature disabled by default");

            const auto disabled = vh::evaluate_feature(feature, *target, false);
            expect(!disabled.allowed, "runtime feature disabled without opt-in");

            const auto unreviewed = vh::evaluate_feature(feature, *target, true, true);
            expect(!unreviewed.allowed, "unreviewed runtime feature remains blocked");
        }

        const auto no_consent =
            vh::evaluate_feature(Feature::RemotePackageInstall, *target, true, false);
        expect(!no_consent.allowed, "persistent write denied without consent");

        const auto with_consent =
            vh::evaluate_feature(Feature::RemotePackageInstall, *target, true, true);
        expect(!with_consent.allowed, "consent does not bypass implementation review");

        const auto unknown = vh::evaluate_feature(static_cast<Feature>(999), *target, true);
        expect(!unknown.allowed, "unknown feature identifier fails closed");
    }

    if (wrong) {
        const auto unsupported = vh::evaluate_feature(Feature::KernelPatches, *wrong, true, true);
        expect(!unsupported.allowed, "kernel patch denied on wrong firmware");
    }

    expect(vh::feature_descriptor(Feature::Count) == nullptr,
           "count sentinel is not a valid feature");

    const auto denied_prepare =
        vh::transition_runtime(RuntimeState::Dormant, RuntimeState::Prepared, false, false);
    expect(!denied_prepare.allowed && denied_prepare.next == RuntimeState::Dormant &&
           denied_prepare.code == TransitionCode::FeatureGateDenied,
           "denied feature cannot enter prepared state");

    const auto prepare =
        vh::transition_runtime(RuntimeState::Dormant, RuntimeState::Prepared, true, false);
    expect(prepare.allowed && prepare.next == RuntimeState::Prepared,
           "allowed feature can prepare");

    const auto activate =
        vh::transition_runtime(RuntimeState::Prepared, RuntimeState::Active, true, false);
    expect(activate.allowed && activate.next == RuntimeState::Active,
           "prepared feature can activate only with gate");

    const auto stop =
        vh::transition_runtime(RuntimeState::Active, RuntimeState::Stopping, false, false);
    expect(stop.allowed && stop.next == RuntimeState::Stopping,
           "stop remains available when feature gate is closed");

    const auto stopped =
        vh::transition_runtime(RuntimeState::Stopping, RuntimeState::Stopped, false, false);
    expect(stopped.allowed && stopped.next == RuntimeState::Stopped,
           "stopping can complete");

    const auto no_cleanup =
        vh::transition_runtime(RuntimeState::Stopped, RuntimeState::Dormant, false, false);
    expect(!no_cleanup.allowed && no_cleanup.next == RuntimeState::Stopped &&
           no_cleanup.code == TransitionCode::CleanupRequired,
           "restart denied until cleanup is confirmed");

    const auto cleanup =
        vh::transition_runtime(RuntimeState::Stopped, RuntimeState::Dormant, false, true);
    expect(cleanup.allowed && cleanup.next == RuntimeState::Dormant,
           "confirmed cleanup permits reset");

    const auto duplicate =
        vh::transition_runtime(RuntimeState::Active, RuntimeState::Active, true, false);
    expect(!duplicate.allowed && duplicate.code == TransitionCode::DuplicateTransition,
           "duplicate transition rejected with stable code");

    const auto invalid =
        vh::transition_runtime(RuntimeState::Dormant, RuntimeState::Active, true, false);
    expect(!invalid.allowed && invalid.code == TransitionCode::InvalidTransition,
           "invalid state jump rejected with stable code");

    const auto unknown_current = vh::transition_runtime(
        static_cast<RuntimeState>(999), RuntimeState::Prepared, true, false);
    expect(!unknown_current.allowed &&
           unknown_current.reason == "unknown runtime state" &&
           unknown_current.code == TransitionCode::UnknownState,
           "unknown current runtime state fails closed");

    const auto unknown_requested = vh::transition_runtime(
        RuntimeState::Dormant, static_cast<RuntimeState>(999), true, true);
    expect(!unknown_requested.allowed &&
           unknown_requested.next == RuntimeState::Dormant &&
           unknown_requested.code == TransitionCode::UnknownState,
           "unknown requested runtime state fails closed");

    const auto failed_without_cleanup = vh::transition_runtime(
        RuntimeState::Failed, RuntimeState::Dormant, false, false);
    expect(!failed_without_cleanup.allowed &&
           failed_without_cleanup.next == RuntimeState::Failed,
           "failed runtime cannot reset without confirmed cleanup");

    const auto failure =
        vh::transition_runtime(RuntimeState::Active, RuntimeState::Failed, false, false);
    expect(failure.allowed && failure.next == RuntimeState::Failed,
           "runtime failure can be recorded");

    if (target) {
        constexpr std::string_view digest =
            "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
        const vh::ModuleManifest good{
            "sample_diag", "1.2.0", "14.00", "14.02", digest,
            vh::kModuleAbiMajor, vh::kModuleAbiMinor,
            static_cast<std::uint32_t>(vh::ModuleCapability::ReadOnlyDiagnostics),
            true, true, false
        };
        expect(vh::validate_module_manifest(good, *target,
               vh::kModuleAbiMajor, vh::kModuleAbiMinor).accepted,
               "accept reviewed trusted metadata within firmware range");

        auto bad = good;
        bad.id = "../payload";
        expect(!vh::validate_module_manifest(bad, *target, 1, 0).accepted,
               "reject path-like module identifier");

        bad = good;
        bad.sha256 = "not-a-hash";
        expect(!vh::validate_module_manifest(bad, *target, 1, 0).accepted,
               "reject malformed digest");

        bad = good;
        bad.auto_start = true;
        expect(!vh::validate_module_manifest(bad, *target, 1, 0).accepted,
               "reject automatic startup");

        bad = good;
        bad.signed_by_trusted_key = false;
        expect(!vh::validate_module_manifest(bad, *target, 1, 0).accepted,
               "reject untrusted signer");

        bad = good;
        bad.reviewed = false;
        expect(!vh::validate_module_manifest(bad, *target, 1, 0).accepted,
               "reject unreviewed module");

        bad = good;
        bad.abi_major = 2;
        expect(!vh::validate_module_manifest(bad, *target, 1, 0).accepted,
               "reject incompatible ABI major");

        bad = good;
        bad.abi_minor = 1;
        expect(!vh::validate_module_manifest(bad, *target, 1, 0).accepted,
               "reject newer ABI minor");

        bad = good;
        bad.capabilities = 1u << 31;
        expect(!vh::validate_module_manifest(bad, *target, 1, 0).accepted,
               "reject unknown capability bits");

        bad = good;
        bad.firmware_min = "14.03";
        expect(!vh::validate_module_manifest(bad, *target, 1, 0).accepted,
               "reject module outside firmware range");

        bad = good;
        bad.firmware_min = "14.02";
        bad.firmware_max = "14.00";
        expect(!vh::validate_module_manifest(bad, *target, 1, 0).accepted,
               "reject inverted firmware range");
    }

    expect(vh::sha256_hex("") ==
           "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
           "SHA-256 empty input known vector");
    expect(vh::sha256_hex("abc") ==
           "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
           "SHA-256 abc known vector");
    expect(vh::sha256_hex("The quick brown fox jumps over the lazy dog") ==
           "d7a8fbb307d7809469ca9abcb0082e4f8d5651e46d3cdb762d02d0bf37c9e592",
           "SHA-256 multi-block known vector");

    {
        vh::Sha256Context split;
        expect(split.update("a"), "incremental SHA accepts first chunk");
        expect(split.update(""), "incremental SHA accepts empty chunk");
        expect(split.update("b"), "incremental SHA accepts second chunk");
        expect(split.update("c"), "incremental SHA accepts third chunk");
        const auto first = split.finalize();
        expect(first == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
               "incremental SHA matches abc across chunk boundaries");
        expect(split.finalize() == first, "SHA finalization is idempotent");
        expect(!split.update("late"), "SHA rejects updates after finalization");

        vh::Sha256Context bytewise;
        constexpr std::string_view message = "The quick brown fox jumps over the lazy dog";
        for (const char c : message)
            expect(bytewise.update(std::string_view(&c, 1u)), "one-byte SHA chunk accepted");
        expect(bytewise.finalize() ==
               "d7a8fbb307d7809469ca9abcb0082e4f8d5651e46d3cdb762d02d0bf37c9e592",
               "one-byte chunks match multi-block known vector");
        expect(vh::sha256_matches_hex(first, "BA7816BF8F01CFEA414140DE5DAE2223B00361A396177A9CB410FF61F20015AD"),
               "digest comparison accepts uppercase hex");
        expect(!vh::sha256_matches_hex(first, "not-a-digest"),
               "digest comparison rejects malformed input");
        expect(!vh::sha256_matches_hex(first, "ca7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"),
               "digest comparison rejects mismatch");
    }


    {
        struct MemoryStream { std::string_view bytes; std::size_t offset{0u}; bool fail{false}; };
        const auto read_memory = [](void* opaque, std::uint8_t* buffer,
                                    std::size_t capacity, std::size_t* count) {
            auto& stream = *static_cast<MemoryStream*>(opaque);
            *count = 0u;
            if (stream.fail) return vh::StreamReadResult::Error;
            if (stream.offset == stream.bytes.size()) return vh::StreamReadResult::EndOfStream;
            const auto amount = std::min(capacity, stream.bytes.size() - stream.offset);
            for (std::size_t i = 0; i < amount; ++i)
                buffer[i] = static_cast<std::uint8_t>(static_cast<unsigned char>(stream.bytes[stream.offset + i]));
            stream.offset += amount; *count = amount;
            return vh::StreamReadResult::Data;
        };
        MemoryStream exact{"streamed content"};
        const auto streamed = vh::sha256_stream(read_memory, &exact, 64u, 3u);
        expect(streamed.status == vh::StreamHashStatus::Ok, "stream accepts bounded input");
        expect(streamed.bytes_hashed == exact.bytes.size(), "stream reports exact byte count");
        expect(streamed.sha256 == vh::sha256_hex(exact.bytes), "stream hash matches direct hash");
        MemoryStream oversized{"123456789"};
        expect(vh::sha256_stream(read_memory, &oversized, 8u, 4u).status == vh::StreamHashStatus::TooLarge,
               "stream rejects data beyond hard limit");
        MemoryStream empty{""};
        const auto empty_result = vh::sha256_stream(read_memory, &empty, 0u, 8u);
        expect(empty_result.status == vh::StreamHashStatus::Ok &&
               empty_result.sha256 == vh::sha256_hex(""), "empty stream allowed at zero limit");
        MemoryStream failed{"data", 0u, true};
        expect(vh::sha256_stream(read_memory, &failed, 32u, 16u).status == vh::StreamHashStatus::ReadError,
               "stream propagates reader errors");
        expect(vh::sha256_stream(nullptr, nullptr, 10u).status == vh::StreamHashStatus::InvalidArgument,
               "stream rejects null reader");
        expect(vh::sha256_stream(read_memory, &empty, 10u, 0u).status == vh::StreamHashStatus::InvalidArgument,
               "stream rejects zero chunk size");
        expect(vh::sha256_stream(read_memory, &empty, 10u, 4097u).status == vh::StreamHashStatus::InvalidArgument,
               "stream rejects oversized chunk size");
    }

    if (failures != 0) {
        std::cerr << failures << " test(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All VH safety-core tests passed\n";
    return EXIT_SUCCESS;
}
