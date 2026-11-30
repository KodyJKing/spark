#pragma once

#include "span_map.hpp"
#include <vector>

namespace Engine::Map::Analysis {

    inline constexpr size_t defaultMaxProblems = 128;

    // Anything suspicious about a tag's parsed layout, tied to a byte range so
    // it can be located in UI. Add new kinds here as new detectors are written.
    enum class ProblemKind {
        Overlap,              // Two or more parsed spans claim the same bytes.
        Gap,                  // Bytes inside the tag that no parsed span covers.
        ProbableBlockPointer, // Looks like a block pointer but isn't labelled as one.
        ProbableTagReference, // Looks like a tag reference but isn't labelled as one.
        OutOfBounds,          // A parsed span extends outside the owning tag.
    };

    struct Problem {
        ProblemKind kind;
        char* start;
        char* end;
    };

    inline const char* problemKindName(ProblemKind kind) {
        switch (kind) {
            case ProblemKind::Overlap: return "Overlap";
            case ProblemKind::Gap: return "Gap";
            case ProblemKind::ProbableBlockPointer: return "Probable BlockPointer";
            case ProblemKind::ProbableTagReference: return "Probable TagReference";
            case ProblemKind::OutOfBounds: return "Outside Tag Range";
        }
        return "?";
    }

    inline void findOutOfBoundsProblems(
        const std::vector<SpanInfo>& spans, char* rangeStart, char* rangeEnd,
        std::vector<Problem>& out, size_t maxProblems = defaultMaxProblems
    ) {
        const auto start = reinterpret_cast<uintptr_t>(rangeStart);
        const auto end = reinterpret_cast<uintptr_t>(rangeEnd);
        for (const auto& info : spans) {
            if (out.size() >= maxProblems) return;
            auto s = reinterpret_cast<uintptr_t>(info.span.start);
            auto e = reinterpret_cast<uintptr_t>(info.span.end);
            if (e > s && (s < start || e > end))
                out.push_back({ProblemKind::OutOfBounds, info.span.start, info.span.end});
        }
    }

    // Overlapping regions are reported once per contiguous run, not per span.
    inline void findOverlapProblems(
        const std::vector<SpanInfo>& spans, std::vector<Problem>& out,
        size_t maxProblems = defaultMaxProblems
    ) {
        if (out.size() >= maxProblems) return;
        
        char* maxEnd = nullptr;
        Problem* last = nullptr;
        for (const auto& info : spans) {
            char* s = info.span.start;
            char* e = info.span.end;
            if (maxEnd != nullptr && s < maxEnd) {
                char* oe = e < maxEnd ? e : maxEnd;
                if (last && s <= last->end) {
                    if (oe > last->end) last->end = oe;
                } else {
                    out.push_back({ProblemKind::Overlap, s, oe});
                    last = &out.back();

                    if (out.size() >= maxProblems) return;
                }
            }
            if (maxEnd == nullptr || e > maxEnd) maxEnd = e;
        }
    }

    struct ProblemOptions {
        // Padding of up to 3 bytes is commonly inserted to restore 4-byte alignment,
        // relative to the tag data start, so gaps that short ending at an aligned offset are usually benign.
        bool ignoreAlignmentGaps = true;
    };

    // Expects spans sorted by start (as produced by analyzeOverlaps).
    inline void findGapProblems(
        const std::vector<SpanInfo>& spans,
        char* rangeStart,
        char* rangeEnd,
        std::vector<Problem>& out,
        const ProblemOptions& options = {},
        size_t maxProblems = defaultMaxProblems
    ) {
        if (out.size() >= maxProblems) return;

        char* cursor = rangeStart;
        auto reportGap = [&](char* start, char* end) {
            if (options.ignoreAlignmentGaps && end - start <= 3 &&
                (end - rangeStart) % 4 == 0) return;
            out.push_back({ProblemKind::Gap, start, end});
        };
        for (const auto& info : spans) {
            char* s = info.span.start;
            char* e = info.span.end;
            if (e <= rangeStart || s >= rangeEnd) continue;
            if (s > cursor) reportGap(cursor, s);
            if (e > cursor) cursor = e;

            if (out.size() >= maxProblems) return;
        }
        if (cursor < rangeEnd) reportGap(cursor, rangeEnd);
    }

    inline std::vector<Problem> findProblems(
        const std::vector<SpanInfo>& spans,
        char* rangeStart,
        char* rangeEnd,
        const ProblemOptions& options = {},
        size_t maxProblems = defaultMaxProblems
    ) {
        std::vector<Problem> problems;
        findOutOfBoundsProblems(spans, rangeStart, rangeEnd, problems, maxProblems);
        findOverlapProblems(spans, problems, maxProblems);
        findGapProblems(spans, rangeStart, rangeEnd, problems, options, maxProblems);
        return problems;
    }

}
