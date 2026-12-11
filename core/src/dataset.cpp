// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "sillage/dataset.h"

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
    d.lens.push(p.lens);
    d.fileType.push(p.fileType);
    d.context.push(p.context);
    d.subject.push(p.subject);
    d.source.push(p.source);
    d.gpsSource.push(p.gpsSource);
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
    d.fingerprint.push(p.fingerprint);
    d.keywords.push(p.keywords);
    d.colorLabels.push(p.colorLabels);
}

void DatasetBuilder::setFolderLabel(std::int32_t folderId, std::string label) {
    data_->folderLabels[folderId] = std::move(label);
}

DatasetPtr DatasetBuilder::build() {
    DatasetPtr result(data_.release());
    data_ = std::make_unique<Dataset>();
    return result;
}

}  // namespace sillage
