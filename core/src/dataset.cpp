// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "sillage/dataset.h"

#include <algorithm>
#include <utility>

#include "sillage/datetime.h"

namespace sillage {

namespace {

// Index of `text` in the dictionary, added at the end the first time it is seen.
int intern(const std::string& text, std::vector<std::string>& dict,
           std::unordered_map<std::string, int>& index) {
    const auto it = index.find(text);
    if (it != index.end()) {
        return it->second;
    }
    const int code = static_cast<int>(dict.size());
    dict.push_back(text);
    index.emplace(text, code);
    return code;
}

std::size_t countState(const std::vector<State>& states, State s) noexcept {
    std::size_t n = 0;
    for (State x : states) {
        n += x == s ? 1 : 0;
    }
    return n;
}

}  // namespace

void DictColumn::push(const Value<std::string>& v) {
    states_.push_back(v.state);
    codes_.push_back(v.isKnown() ? intern(v.value, dict_, index_) : 0);
}

std::size_t DictColumn::count(State s) const noexcept {
    return countState(states_, s);
}

void SetColumn::push(const Value<std::vector<std::string>>& v) {
    states_.push_back(v.state);
    std::vector<int> codes;
    if (v.isKnown()) {
        codes.reserve(v.value.size());
        for (const std::string& item : v.value) {
            codes.push_back(intern(item, dict_, index_));
        }
    }
    codes_.push_back(std::move(codes));
}

std::size_t SetColumn::count(State s) const noexcept {
    return countState(states_, s);
}

void DatasetBuilder::add(const Photo& p) {
    Dataset& d = *data_;
    d.takenAt.push(p.takenAt);
    if (p.takenAt.isKnown()) {
        const CivilTime t = civilFromLocalSeconds(p.takenAt.value);
        d.year.push(Value<std::int32_t>::known(t.year));
        d.month.push(Value<std::int32_t>::known(t.month));
    } else {
        Value<std::int32_t> none;  // the state of the date: absent stays absent, unusable stays unusable
        none.state = p.takenAt.state;
        d.year.push(none);
        d.month.push(none);
    }
    d.camera.push(p.camera);
    d.make.push(p.make);
    d.lens.push(p.lens);
    d.fileType.push(p.fileType);
    d.context.push(p.context);
    d.folderContext.push(p.context);
    d.subject.push(p.subject);
    d.source.push(p.source);
    d.gpsSource.push(p.gpsSource);
    d.exposureProgram.push(p.exposureProgram);
    d.pictureStyle.push(p.pictureStyle);
    d.fileKind.push(p.fileKind);
    d.exposureCompensation.push(p.exposureCompensation);
    d.focalLength.push(p.focalLength);
    d.focalLength35.push(p.focalLength35);
    d.aperture.push(p.aperture);
    d.iso.push(p.iso);
    d.shutterSpeedS.push(p.shutterSpeedS);
    d.latitude.push(p.latitude);
    d.longitude.push(p.longitude);
    d.folderId.push(p.folderId);
    // A catalog or an XMP file writes 0 for "not rated": that is no rating at all, so it is absent here and never
    // counts as a rating of zero in an average or a distribution.
    const bool unrated = p.rating.isKnown() && p.rating.value == 0;
    d.rating.push(unrated ? Value<std::int32_t>::absent() : p.rating);
    d.ratingMax.push(p.ratingMax);
    d.versions.push(p.versions);
    d.rejected.push(p.rejected);
    d.edited.push(p.edited);
    d.editedAny.push(p.editedAny);
    d.picked.push(p.picked);
    d.developed.push(p.developed);
    d.fingerprint.push(p.fingerprint);
    d.keywords.push(p.keywords);
    d.colorLabels.push(p.colorLabels);
}

void DatasetBuilder::setFolderLabel(std::int32_t folderId, std::string label) {
    data_->folderLabels[folderId] = std::move(label);
}

namespace {

// A lens is a zoom when the focal lengths it was used at spread by more than this ratio. A prime read by EXIF
// still varies a little (49, 50 and 51 mm are the same lens), so a strict equality would make every lens a zoom.
constexpr double kZoomRatio = 1.15;
// Fewer shots than this cannot tell a prime from a zoom used at one setting.
constexpr std::size_t kMinShotsToTell = 3;

// Fills the "lens kind" column: every photo gets the kind of its lens ("prime" or "zoom"), or nothing when the
// lens is unknown or too rarely seen to tell. The kind belongs to the lens, so a photo without a focal length of
// its own still gets it.
void deriveLensKind(Dataset& d) {
    struct Span {
        double lo = 0, hi = 0;
        std::size_t shots = 0;
    };
    std::vector<Span> spans(d.lens.dictionary().size());
    for (std::size_t i = 0; i < d.lens.size(); ++i) {
        if (!d.lens.known(i) || !d.focalLength.known(i) || d.focalLength.value(i) <= 0) continue;
        Span& s = spans[static_cast<std::size_t>(d.lens.code(i))];
        const double f = d.focalLength.value(i);
        s.lo = s.shots == 0 ? f : std::min(s.lo, f);
        s.hi = s.shots == 0 ? f : std::max(s.hi, f);
        ++s.shots;
    }
    for (std::size_t i = 0; i < d.lens.size(); ++i) {
        Value<std::string> kind;
        if (d.lens.known(i)) {
            const Span& s = spans[static_cast<std::size_t>(d.lens.code(i))];
            if (s.shots >= kMinShotsToTell) kind = Value<std::string>::known(s.hi > s.lo * kZoomRatio ? "zoom" : "prime");
        }
        d.lensKind.push(kind);
    }
}

}  // namespace

DatasetPtr DatasetBuilder::build() {
    deriveLensKind(*data_);
    DatasetPtr result(data_.release());
    data_ = std::make_unique<Dataset>();
    return result;
}

}  // namespace sillage
