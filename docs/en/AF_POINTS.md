# AF points and areas: what ExifTool can read

French version: [../fr/AF_POINTS.md](../fr/AF_POINTS.md).

**Status: in development (0.26.0).** Sillage reads the position for Sony, Fujifilm, Olympus, Panasonic and the Nikon bodies
with `AFAreaXPosition`; only Sony, Fujifilm and Olympus were tried on real files. Canon, Pentax and Nikon DSLRs: not yet.

Source: ExifTool 13.68 (its tag list `exiftool -listx -f` and the comments of its modules). **Nothing was checked on a real file.**
A tag known to ExifTool is not necessarily written by a given camera.

## Look at a file

```
exiftool -a -G1 -s "-*AF*" "-*Focus*" "-Face*" "-Subject*" photo.NEF
```

## Usable positions, make by make

| Make | Position tags | Coordinates | Value |
|---|---|---|---|
| Nikon (Expeed 7: Z8, Z9, Z6III, Zf, Z5II, Z50II) | `AFAreaXPosition`, `AFAreaYPosition`, `AFAreaWidth`, `AFAreaHeight`, `AFImageWidth`, `AFImageHeight` | pixels, origin top left | very high |
| Nikon (other generations) | other `AFInfo` / `AFInfo2` structures (see appendix) | to check per generation | high |
| Canon | `AFAreaXPositions`, `AFAreaYPositions`, `AFAreaWidths`, `AFAreaHeights`, `AFPointsInFocus`, `AFPointsSelected`, `PrimaryAFPoint`, `AFImageWidth/Height` | origin at the center; Y up on EOS, apparently down on PowerShot | very high |
| Sony | `FocusLocation`, `FocusLocation2`, `FocusFrameSize` | image size and point, to confirm on a file; ExifTool notes the center is written when the position is unknown | very high, beware of the false center |
| Fujifilm | `FocusPixel`, `AFAreaPointSize`, `AFAreaZoneSize`, `FacePositions` | pixels; reference image to check | high |
| Olympus / OM System | `AFSelectedArea`, `AFFocusArea`, `AFFrameSize`, `AFPointSelected`, `AFAreas`, `FaceDetectArea` | X Y width height in `AFFrameSize`; `AFPointSelected` in percent; `AFAreas` 0 to 255 | very high |
| Panasonic (and some Leica) | `AFPointPosition`, `AFAreaSize`, `Face#Position` | 0.0 to 1.0, center of the area; "none" or "n/a" possible | high |
| Pentax | `AFAreas`, `AFAreaSize`, `AFFrameSize`, `AFPointSelected`, `AFPointsInFocus` | within `AFFrameSize`; depends on the model | high on recent models |
| Ricoh | `AFAreaXPosition`, `AFAreaYPosition` (and `...1`) | manual AF position, in the full image (`...1`: 1280 x 864 image) | partial |
| Casio | `AFPointPosition` | two fractions | low |
| Minolta | `SpotFocusPointX/Y`, `AFPoint` | depends on the model | low |
| Apple | `SubjectArea` (EXIF), `FocusPosition`, `AFMeasuredDepth`, `AFConfidence` | `FocusPosition` is about focusing, not a point in the frame | to check |
| Any make | EXIF `SubjectArea`, `SubjectLocation`, XMP regions (`RegionType`, `RegionFocusUsage`) | pixels or fractions | rarely filled |
| Sigma, Samsung, Sanyo, Kodak, DJI, GoPro, others | point name, mode or faces only (see appendix) | none | low |

## Nikon Expeed 7 in detail (`AFInfo2V0400`)

| Tag | Content |
|---|---|
| `AFDetectionMethod` | phase, contrast or hybrid |
| `AFAreaMode` | area mode at the shot: pinpoint, single, wide S/L/C1/C2, auto area, dynamic S/M/L, 3D tracking |
| `AFCoordinatesAvailable` | tells whether the coordinates or the point list are filled |
| `AFPointsUsed` | auto area and 3D tracking, while the camera has no target; never together with the coordinates |
| `AFImageWidth`, `AFImageHeight` | frame of the coordinates |
| `AFAreaXPosition`, `AFAreaYPosition` | position of the area |
| `AFAreaWidth`, `AFAreaHeight` | size of the area |
| `FocusPositionHorizontal/Vertical` | position in steps (C, left, up...), computed by ExifTool with partly estimated divisors |
| `FocusResult` | `Focus` or `Out of Focus`; in manual focus, the viewfinder indicator |

## Findings on real files

Read on 2026-12-31 with ExifTool 13.68 on sample files.

| Camera | Shots | Finding |
|---|---|---|
| Sony ILCE-7CM2 | 5 | `FocusLocation` = width height X Y (7008 4672 ...), `FocusFrameSize` 1073x808; on vertical shots the frame stays the sensor's (landscape) |
| Fujifilm X100VI | 7 | `FocusPixel` relative to `ExifImageWidth/Height`: 4416 x 2944 in the RAF, 7728 x 5152 in the JPG; a re-saved vertical JPG has its dimensions swapped, not the point; all centered |
| Olympus E-M5 Mark II | 4 | `AFPointSelected` in percent (3 centered), one shot with no position |
| Nikon D7200 | 6 | name of the AF point only (`AFPointsUsed`: C6, D3, D5) |

No Nikon Z, Canon, Panasonic nor Pentax file. Off-center frames are still to be confirmed by the person who took the pictures.

## What Sillage could do with it

- A map of AF positions, filtered by camera, lens, focal length, context, period.
- The share of each area mode and detection method.
- The size of the area relative to the image.
- The share of photos marked "out of focus", without concluding they are blurred.

## Limits and points to settle

- The AF area is not where the picture is sharp; focus and recompose gives a misleading center.
- Store the position as a fraction of the image (`X / AFImageWidth`), not in pixels.
- Vertical photos: do the coordinates follow the sensor or the rotated image? To check.
- DX and cropped modes: frame to check.
- New tags to add to the list in `providers/exiftool/src/exiftool.cpp`, then a re-index.
- Tests: about ten original files per make, with known and different points.

## Appendix: every AF related tag known to ExifTool

Automatic extraction of the names `AF*`, `*Focus*`, faces and subject. It also holds menu settings (NikonCustom, CanonCustom),
focus distances and tuning data (Qualcomm) that are not positions. `#` stands for a number.

### APP12

| ExifTool table | Tags |
|---|---|
| `APP12::PictureInfo` | `FocusMode`, `FocusPos` |

### Apple

| ExifTool table | Tags |
|---|---|
| `Apple::Main` | `AFConfidence`, `AFMeasuredDepth`, `AFPerformance`, `AFStable`, `FocusDistanceRange`, `FocusPosition` |

### Canon

| ExifTool table | Tags |
|---|---|
| `Canon::AFConfig` | `AFAccelDecelTracking`, `AFAreaSelectionMethod`, `AFAssistBeam`, `AFConfigTool`, `AFPointDisplayDuringFocus`, `AFPointSwitching`, `AFStatusViewfinder`, `AFTrackingSensitivity` |
| `Canon::AFInfo` | `AFAreaHeight`, `AFAreaWidth`, `AFAreaXPositions`, `AFAreaYPositions`, `AFImageHeight`, `AFImageWidth`, `AFPointsInFocus` |
| `Canon::AFInfo2` | `AFAreaHeights`, `AFAreaMode`, `AFAreaWidths`, `AFAreaXPositions`, `AFAreaYPositions`, `AFImageHeight`, `AFImageWidth`, `AFInfoSize`, `AFPointsInFocus`, `AFPointsSelected` |
| `Canon::AFMicroAdj` | `AFMicroAdjMode`, `AFMicroAdjValue` |
| `Canon::AFTrackingR5m2` | `AFDetectedParts`, `AFDetectedSubject`, `AFEyeUsed`, `AFFocusDistance`, `AFFocusPosition`, `AFSamplingRate`, `AFTrackingArea`, `AFTrackingTarget` |
| `Canon::CameraInfo1000D` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo1DX` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo1DmkIII` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo1DmkIV` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo40D` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo450D` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo500D` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo50D` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo550D` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo5D` | `AFPointsInFocus5D` |
| `Canon::CameraInfo5DmkII` | `AFAssistBeam`, `AFMicroAdjAllValue`, `AFMicroAdjByLensValue`, `AFMicroAdjMode`, `AFOnAELockButtonSwitch`, `AFPointAreaExpansion`, `AFPointSelectionMethod`, `FocusDistanceLower`, `FocusDistanceUpper`, `FocusingScreen` |
| `Canon::CameraInfo5DmkIII` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo600D` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo60D` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo650D` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo6D` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo70D` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo750D` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo7D` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfo80D` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::CameraInfoR3` | `AFTrackingHistory` |
| `Canon::CameraInfoR5m2` | `AFTrackingHistory` |
| `Canon::CameraInfoR6` | `AFTrackingHistory` |
| `Canon::CameraInfoR6m2` | `AFTrackingHistory` |
| `Canon::CameraInfoR6m3` | `AFTrackingHistory` |
| `Canon::CameraInfoR7` | `AFTrackingHistory` |
| `Canon::CameraSettings` | `AFPoint`, `FocusBracketing`, `FocusContinuous`, `FocusMode`, `FocusRange` |
| `Canon::FaceDetect1` | `Face#Position`, `FaceDetectFrameSize`, `FacesDetected` |
| `Canon::FaceDetect2` | `FacesDetected` |
| `Canon::FaceDetect3` | `FacesDetected` |
| `Canon::FileInfo` | `FocusDistanceLower`, `FocusDistanceUpper` |
| `Canon::FilterInfo` | `SoftFocusFilter` |
| `Canon::FocusBracketingInfo` | `FocusBracketing`, `FocusBracketingCropDepthComposite`, `FocusBracketingDepthComposite`, `FocusBracketingExposureSmoothing`, `FocusBracketingFlashInterval`, `FocusBracketingFocusIncrement`, `FocusBracketingImageCount` |
| `Canon::Main` | `AFPointsInFocus1D` |
| `Canon::ShotInfo` | `AFPointsInFocus`, `FocusDistanceLower`, `FocusDistanceUpper` |

### CanonCustom

| ExifTool table | Tags |
|---|---|
| `CanonCustom::Functions10D` | `AFAssist`, `AFPointRegistration` |
| `CanonCustom::Functions1D` | `AFPointActivationArea`, `AFPointIllumination`, `AFPointSelection`, `AFPointSpotMetering`, `FocusingScreen` |
| `CanonCustom::Functions2` | `AELockMeterModeAfterFocus`, `AFAndMeteringButtons`, `AFAreaSelectMethod`, `AFAssistBeam`, `AFDuringLiveView`, `AFMicroadjustment`, `AFOnAELockButtonSwitch`, `AFPointAreaExpansion`, `AFPointAutoSelection`, `AFPointBrightness`, `AFPointDisplayDuringFocus`, `AFPointSelectionMethod`, `FocusDisplayAIServoAndMF`, `FocusRingRotation`, `FocusingScreen`, `RFLensMFFocusRingSensitivity` |
| `CanonCustom::Functions20D` | `AFAssistBeam`, `AFPointSelectionMethod` |
| `CanonCustom::Functions30D` | `AFAssistBeam`, `AFPointSelectionMethod` |
| `CanonCustom::Functions350D` | `AFAssistBeam` |
| `CanonCustom::Functions400D` | `AFAssistBeam` |
| `CanonCustom::Functions5D` | `AFAssistBeam`, `AFPointActivationArea`, `AFPointSelectionMethod`, `FocusingScreen` |
| `CanonCustom::FunctionsD30` | `AFAssist` |
| `CanonCustom::PersonalFuncs` | `PF14DisableFocusSearch`, `PF16AutoFocusPointShoot` |

### Casio

| ExifTool table | Tags |
|---|---|
| `Casio::FaceInfo1` | `Face#Position`, `FaceDetectFrameSize`, `FacesDetected` |
| `Casio::FaceInfo2` | `Face#Position`, `FaceDetectFrameSize`, `FacesDetected` |
| `Casio::Main` | `AFPoint`, `FocusMode` |
| `Casio::Type2` | `AFMode`, `AFPointPosition`, `FacesDetected`, `FocusMode` |

### Composite

| ExifTool table | Tags |
|---|---|
| `Composite` | `AutoFocus`, `FocusDistance`, `FocusDistance2` |

### DICOM

| ExifTool table | Tags |
|---|---|
| `DICOM::Main` | `DepthsOfFocus`, `FocusDepth`, `FocusMethod`, `SoftTissueFocusThermalIndex`, `SubjectArea`, `SubjectLocation`, `XFocusCenter`, `YFocusCenter` |

### DJI

| ExifTool table | Tags |
|---|---|
| `DJI::Info` | `AFDebugInfo` |

### Exif

| ExifTool table | Tags |
|---|---|
| `Exif::Main` | `SubjectArea`, `SubjectLocation` |

### FLIR

| ExifTool table | Tags |
|---|---|
| `FLIR::CameraInfo` | `FocusDistance`, `FocusStepCount` |

### FlashPix

| ExifTool table | Tags |
|---|---|
| `FlashPix::ImageInfo` | `SubjectLocation` |

### FujiFilm

| ExifTool table | Tags |
|---|---|
| `FujiFilm::AFCSettings` | `AF-CSetting`, `AF-CSpeedTrackingSensitivity`, `AF-CTrackingSensitivity`, `AF-CZoneAreaSwitching` |
| `FujiFilm::FaceRecInfo` | `Face#Birthday`, `Face#Category`, `Face#Name` |
| `FujiFilm::FocusSettings` | `AFAreaMode`, `AFAreaPointSize`, `AFAreaZoneSize`, `FocusMode2` |
| `FujiFilm::Main` | `AFMode`, `FacePositions`, `FacesDetected`, `FocusMode`, `FocusPixel`, `FocusWarning` |
| `FujiFilm::PrioritySettings` | `AF-CPriority`, `AF-SPriority` |

### GoPro

| ExifTool table | Tags |
|---|---|
| `GoPro::GPMF` | `FaceDetected` |

### H264

| ExifTool table | Tags |
|---|---|
| `H264::Camera1` | `Focus` |

### Kandao

| ExifTool table | Tags |
|---|---|
| `Kandao::Main` | `AF_FN` |

### Kodak

| ExifTool table | Tags |
|---|---|
| `Kodak::IFD` | `AFMode`, `FocusEdgeMap`, `FocusMode` |
| `Kodak::Main` | `FocusMode` |
| `Kodak::TextualInfo` | `AFMode` |

### MIE

| ExifTool table | Tags |
|---|---|
| `MIE::Camera` | `FocusMode` |
| `MIE::Lens` | `FocusDistance` |

### MWG

| ExifTool table | Tags |
|---|---|
| `MWG::Regions` | `RegionFocusUsage`, `RegionType` |

### MXF

| ExifTool table | Tags |
|---|---|
| `MXF::Main` | `AFDAndBarData` |

### Minolta

| ExifTool table | Tags |
|---|---|
| `Minolta::CameraInfoA100` | `AFAreaMode`, `AFMode`, `AFPoint`, `AFSensorActive`, `AFStatusActiveSensor`, `AFStatusBottom`, `AFStatusBottom-left`, `AFStatusBottom-right`, `AFStatusCenterHorizontal`, `AFStatusCenterVertical`, `AFStatusLeft`, `AFStatusMiddleHorizontal`, `AFStatusRight`, `AFStatusTop`, `AFStatusTop-left`, `AFStatusTop-right`, `FocusLocked` |
| `Minolta::CameraSettings` | `FocusArea`, `FocusDistance`, `FocusMode`, `SpotFocusPointX`, `SpotFocusPointY`, `WideFocusZone` |
| `Minolta::CameraSettings7D` | `AFPoints`, `FocusMode` |
| `Minolta::CameraSettingsA100` | `AFAreaIllumination`, `AFAreaMode`, `AFAssist`, `AFPointSelected`, `FocusHoldButton`, `FocusMode`, `FocusModeSwitch` |
| `Minolta::WBInfoA100` | `FocusDistance` |

### Nikon

| ExifTool table | Tags |
|---|---|
| `Nikon::AFInfo` | `AFAreaMode`, `AFPoint`, `AFPointsInFocus` |
| `Nikon::AFInfo2V0100` | `AFAreaHeight`, `AFAreaMode`, `AFAreaWidth`, `AFAreaXPosition`, `AFAreaYPosition`, `AFDetectionMethod`, `AFImageHeight`, `AFImageWidth`, `AFInfo2Version`, `AFPointsSelected`, `AFPointsUsed`, `ContrastDetectAFInFocus`, `FocusPointSchema` |
| `Nikon::AFInfo2V0101` | `AFAreaHeight`, `AFAreaMode`, `AFAreaWidth`, `AFAreaXPosition`, `AFAreaYPosition`, `AFDetectionMethod`, `AFImageHeight`, `AFImageWidth`, `AFInfo2Version`, `AFPointsInFocus`, `AFPointsSelected`, `AFPointsUsed`, `ContrastDetectAFInFocus`, `FocusPointSchema` |
| `Nikon::AFInfo2V0200` | `AFAreaMode`, `AFInfo2Version`, `AFPointsUsed` |
| `Nikon::AFInfo2V0300` | `AFAreaHeight`, `AFAreaMode`, `AFAreaWidth`, `AFAreaXPosition`, `AFAreaYPosition`, `AFCoordinatesAvailable`, `AFDetectionMethod`, `AFImageHeight`, `AFImageWidth`, `AFInfo2Version`, `AFPointsUsed`, `FocusPointSchema`, `FocusPositionHorizontal`, `FocusPositionVertical` |
| `Nikon::AFInfo2V0400` | `AFAreaHeight`, `AFAreaMode`, `AFAreaWidth`, `AFAreaXPosition`, `AFAreaYPosition`, `AFCoordinatesAvailable`, `AFDetectionMethod`, `AFImageHeight`, `AFImageWidth`, `AFInfo2Version`, `AFPointsUsed`, `FocusPositionHorizontal`, `FocusPositionVertical`, `FocusResult` |
| `Nikon::AFTune` | `AFFineTune`, `AFFineTuneAdj`, `AFFineTuneAdjTele`, `AFFineTuneIndex` |
| `Nikon::AVITags` | `FocusMode` |
| `Nikon::FaceDetect` | `Face#Position`, `FaceDetectFrameSize`, `FacesDetected` |
| `Nikon::IntervalInfoD6` | `FocusShiftExposureLock`, `FocusShiftInterval`, `FocusShiftNumberShots`, `FocusShiftStepWidth` |
| `Nikon::LensData01` | `AFAperture`, `FocusDistance`, `FocusPosition` |
| `Nikon::LensData0204` | `AFAperture`, `FocusDistance`, `FocusPosition` |
| `Nikon::LensData0800` | `AFAperture`, `FocusDistance`, `FocusDistanceRangeWidth`, `FocusStepsFromInfinity` |
| `Nikon::Main` | `AFResponse`, `FocusMode`, `ManualFocusDistance` |
| `Nikon::MenuSettingsZ6III` | `AFAreaMode`, `FocusShiftExposureLock`, `FocusShiftInterval`, `FocusShiftNumberShots`, `FocusShiftStepWidth`, `LinkVRToFocusPoint`, `SaveFocusPosition` |
| `Nikon::MenuSettingsZ6IIIv2` | `AFAreaMode`, `FocusShiftExposureLock`, `FocusShiftInterval`, `FocusShiftNumberShots`, `FocusShiftStepWidth`, `LinkVRToFocusPoint` |
| `Nikon::MenuSettingsZ7II` | `FocusShiftExposureLock`, `FocusShiftInterval`, `FocusShiftNumberShots`, `FocusShiftStepWidth`, `MovieFocusMode` |
| `Nikon::MenuSettingsZ8` | `AFAreaMode`, `FocusShiftExposureLock`, `FocusShiftInterval`, `FocusShiftNumberShots`, `FocusShiftStepWidth`, `MovieFocusMode` |
| `Nikon::MenuSettingsZ8v1` | `AFFineTune` |
| `Nikon::MenuSettingsZ8v2` | `AFFineTune` |
| `Nikon::MenuSettingsZ9` | `AFAreaMode`, `AFFineTune`, `FocusShiftExposureLock`, `FocusShiftInterval`, `FocusShiftNumberShots`, `FocusShiftStepWidth`, `MovieFocusMode` |
| `Nikon::MenuSettingsZ9v3` | `AFAreaMode`, `AFFineTune`, `FocusShiftAutoReset`, `FocusShiftExposureLock`, `FocusShiftInterval`, `FocusShiftNumberShots`, `FocusShiftStepWidth`, `MovieFocusMode` |
| `Nikon::MenuSettingsZ9v4` | `AFAreaMode`, `AFFineTune`, `FocusShiftAutoReset`, `FocusShiftExposureLock`, `FocusShiftInterval`, `FocusShiftNumberShots`, `FocusShiftStepWidth`, `MovieFocusMode` |
| `Nikon::NCTG` | `FocusMode` |
| `Nikon::Offset13InfoZ9` | `AFAreaInitialHeight`, `AFAreaInitialWidth`, `AFAreaInitialXPosition`, `AFAreaInitialYPosition` |
| `Nikon::SeqInfoZ6iiiv2` | `FocusShiftShooting` |
| `Nikon::SeqInfoZ9` | `FocusShiftShooting` |
| `Nikon::ShotInfoD300a` | `AFFineTuneAdj` |
| `Nikon::ShotInfoD300b` | `AFFineTuneAdj` |
| `Nikon::Type2` | `Focus` |

### NikonCustom

| ExifTool table | Tags |
|---|---|
| `NikonCustom::SettingsD3` | `AF-CPrioritySelection`, `AF-OnForMB-D10`, `AF-SPrioritySelection`, `AFActivation`, `AFAssist`, `AFOnButton`, `AFPointBrightness`, `AFPointIllumination`, `AFPointSelection`, `FocusPointWrap`, `FocusTrackingLockOn` |
| `NikonCustom::SettingsD4` | `AF-CPrioritySelection`, `AF-SPrioritySelection`, `AFActivation`, `AFModeRestrictions`, `AFOnButton`, `AFPointBrightness`, `AFPointIllumination`, `AFPointSelection`, `FocusPointWrap`, `FocusTrackingLockOn`, `LensFocusFunctionButtons` |
| `NikonCustom::SettingsD40` | `AFAreaModeSetting`, `AFAssist`, `FocusModeSetting` |
| `NikonCustom::SettingsD5` | `AF-CPrioritySelection`, `AF-OnButton`, `AF-SPrioritySelection`, `AFActivation`, `AFModeRestrictions`, `AFPointBrightness`, `AFPointIllumination`, `FocusPointWrap`, `LensFocusFunctionButtons`, `NumberOfFocusPoints`, `Three-DTrackingFaceDetection` |
| `NikonCustom::SettingsD500` | `AF-CPrioritySelection`, `AF-OnButton`, `AF-SPrioritySelection`, `AFActivation`, `AFModeRestrictions`, `AFPointBrightness`, `AFPointIllumination`, `FocusPointWrap`, `LensFocusFunctionButtons`, `NumberOfFocusPoints`, `Three-DTrackingFaceDetection` |
| `NikonCustom::SettingsD5000` | `AFAreaModeSetting`, `AFAssist` |
| `NikonCustom::SettingsD5100` | `AF-CPrioritySelection`, `AFAssist` |
| `NikonCustom::SettingsD5200` | `AF-CPrioritySelection`, `AFAssist`, `NumberOfFocusPoints` |
| `NikonCustom::SettingsD610` | `AF-CPrioritySelection`, `AF-SPrioritySelection`, `AFAssist`, `AFPointIllumination`, `FocusPointWrap`, `FocusTrackingLockOn`, `NumberOfFocusPoints` |
| `NikonCustom::SettingsD700` | `AF-CPrioritySelection`, `AF-OnForMB-D10`, `AF-SPrioritySelection`, `AFActivation`, `AFAssist`, `AFPointIllumination`, `AFPointSelection`, `FocusPointWrap`, `FocusTrackingLockOn` |
| `NikonCustom::SettingsD7000` | `AF-CPrioritySelection`, `AF-OnForMB-D11`, `AF-SPrioritySelection`, `AFAssist`, `AFPointIllumination`, `FocusPointWrap`, `FocusTrackingLockOn`, `NumberOfFocusPoints` |
| `NikonCustom::SettingsD80` | `AFAreaIllumination`, `AFAreaModeSetting`, `AFAssist`, `FocusAreaSelection` |
| `NikonCustom::SettingsD810` | `AF-CPrioritySelection`, `AF-OnForMB-D12`, `AF-SPrioritySelection`, `AFActivation`, `AFAssist`, `AFModeRestrictions`, `AFPointBrightness`, `AFPointIllumination`, `AFPointSelection`, `FocusPointWrap`, `FocusTrackingLockOn`, `LensFocusFunctionButtons` |
| `NikonCustom::SettingsD850` | `AF-CPrioritySelection`, `AF-OnButton`, `AF-SPrioritySelection`, `AFActivation`, `AFModeRestrictions`, `AFPointBrightness`, `AFPointIllumination`, `AFPointSelection`, `FocusPointWrap`, `LensFocusFunctionButtons`, `Three-DTrackingFaceDetection` |
| `NikonCustom::SettingsD90` | `AFAreaModeSetting`, `AFAssist`, `AFPointIllumination`, `CenterFocusPoint`, `FocusPointWrap` |
| `NikonCustom::SettingsZ6III` | `AF-AssistIlluminator`, `AF-CPrioritySelection`, `AF-OnOutOfFocusRelease`, `AF-SPrioritySelection`, `AFActivation`, `AFOnButton`, `AFPointSel`, `FocusPeakingDisplay`, `FocusPeakingHighlightColor`, `FocusPeakingLevel`, `FocusPointPersistence`, `FocusPointWrap`, `ManualFocusPointIllumination`, `ManualFocusRingInAFMode` |
| `NikonCustom::SettingsZ8` | `AF-AssistIlluminator`, `AF-CFocusDisplay`, `AF-CPrioritySelection`, `AF-OnOutOfFocusRelease`, `AF-SPrioritySelection`, `AFActivation`, `AFOnButton`, `AFPointSel`, `AutoFocusModeRestrictions`, `FocusPeakingDisplay`, `FocusPeakingHighlightColor`, `FocusPeakingLevel`, `FocusPointLock`, `FocusPointPersistence`, `FocusPointWrap`, `ManualFocusPointIllumination`, `ManualFocusRingInAFMode`, `MovieFocusPointLock`, `ReverseFocusRing` |
| `NikonCustom::SettingsZ9` | `AF-AssistIlluminator`, `AF-CFocusDisplay`, `AF-CPrioritySelection`, `AF-OnOutOfFocusRelease`, `AF-SPrioritySelection`, `AFActivation`, `AFOnButton`, `AFPointSel`, `AutoFocusModeRestrictions`, `FocusPeakingDisplay`, `FocusPeakingHighlightColor`, `FocusPeakingLevel`, `FocusPointLock`, `FocusPointPersistence`, `FocusPointWrap`, `ManualFocusPointIllumination`, `ManualFocusRingInAFMode`, `MovieFocusPointLock`, `ReverseFocusRing` |
| `NikonCustom::SettingsZ9v4` | `AF-AssistIlluminator`, `AF-CFocusDisplay`, `AF-CPrioritySelection`, `AF-OnOutOfFocusRelease`, `AF-SPrioritySelection`, `AFActivation`, `AFOnButton`, `AFPointSel`, `AutoFocusModeRestrictions`, `FocusPeakingDisplay`, `FocusPeakingHighlightColor`, `FocusPeakingLevel`, `FocusPointLock`, `FocusPointPersistence`, `FocusPointWrap`, `ManualFocusPointIllumination`, `ManualFocusRingInAFMode`, `MovieFocusPointLock`, `ReverseFocusRing` |

### NikonSettings

| ExifTool table | Tags |
|---|---|
| `NikonSettings::Main` | `AF-AssistIlluminator`, `AF-CPrioritySel`, `AF-OnButton`, `AF-SPrioritySel`, `AFActivation`, `AFAreaMode`, `AFPointSel`, `AutoFocusModeRestrictions`, `FocusPeakingHighlightColor`, `FocusPeakingLevel`, `FocusPointBrightness`, `FocusPointPersistence`, `FocusPointSelectionSpeed`, `FocusPointWrap`, `ManualFocusPointIllumination`, `ManualFocusRingInAFMode`, `RecallShootFuncFocusTracking`, `ReverseFocusRing`, `SaveFocus`, `Three-DTrackingFaceDetection` |

### Olympus

| ExifTool table | Tags |
|---|---|
| `Olympus::AFTargetInfo` | `AFFocusArea`, `AFFrameSize`, `AFSelectedArea` |
| `Olympus::CameraSettings` | `AFAreas`, `AFFineTune`, `AFFineTuneAdj`, `AFPointSelected`, `AFSearch`, `AFTargetInfo`, `FocusBracketStepSize`, `FocusMode`, `FocusProcess` |
| `Olympus::FocusInfo` | `AFPoint`, `AFPointDetails`, `AutoFocus`, `FocusDistance`, `FocusInfoVersion`, `FocusStepCount`, `FocusStepInfinity`, `FocusStepNear` |
| `Olympus::ImageProcessing` | `FaceDetectArea`, `FaceDetectFrameCrop`, `FaceDetectFrameSize`, `FacesDetected` |
| `Olympus::Main` | `AFResult`, `FocusMode`, `FocusRange`, `FocusStepCount`, `FocusStepInfinity`, `FocusStepNear`, `ManualFocusDistance` |

### OpenEXR

| ExifTool table | Tags |
|---|---|
| `OpenEXR::Main` | `FocusDistance` |

### Panasonic

| ExifTool table | Tags |
|---|---|
| `Panasonic::FaceDetInfo` | `Face#Position`, `NumFacePositions` |
| `Panasonic::FaceRecInfo` | `RecognizedFace#Age`, `RecognizedFace#Name`, `RecognizedFace#Position` |
| `Panasonic::FocusInfo` | `FocusDistance` |
| `Panasonic::Leica6` | `FocusDistance` |
| `Panasonic::Leica9` | `FocusDistance` |
| `Panasonic::Main` | `AFAreaMode`, `AFAreaSize`, `AFAssistLamp`, `AFPointPosition`, `AFSubjectDetection`, `DarkFocusEnvironment`, `FacesDetected`, `FocusBracket`, `FocusMode`, `PostFocusMerging` |

### PanasonicRaw

| ExifTool table | Tags |
|---|---|
| `PanasonicRaw::CameraIFD` | `FacesDetected`, `FocusStepCount`, `FocusStepNear` |

### Pentax

| ExifTool table | Tags |
|---|---|
| `Pentax::AFInfo` | `AFCHold`, `AFCPointTracking`, `AFCSensitivity`, `AFDefocus`, `AFHold`, `AFIntegrationTime`, `AFPointValues`, `AFPointsInFocus`, `AFPointsSelected`, `AFPointsUnknown`, `AFPointsUnknown1`, `AFPointsUnknown2`, `AFPredictor` |
| `Pentax::AFInfoK3III` | `AFAreaSize`, `AFAreas`, `AFFrameSize`, `AFInfoK3III`, `AFMode`, `AFSelectionMode` |
| `Pentax::AFPointInfo` | `AFPointsInFocus`, `AFPointsSelected`, `AFPointsSpecial` |
| `Pentax::CAFPointInfo` | `CAFPointsInFocus` |
| `Pentax::CameraSettings` | `AFPointMode`, `AFPointSelected2`, `FocusMode2` |
| `Pentax::FaceInfo` | `FacePosition`, `FacesDetected` |
| `Pentax::FaceInfoK3III` | `Face#AArea`, `Face#AEye1`, `Face#AEye2`, `Face#BArea`, `Face#BEye1`, `Face#BEye2`, `FacesDetectedA`, `FacesDetectedB` |
| `Pentax::FacePos` | `Face#Position` |
| `Pentax::FaceSize` | `Face#Size` |
| `Pentax::LensData` | `FocusRangeIndex`, `MinFocusDistance` |
| `Pentax::Main` | `AFAdjustment`, `AFPointSelected`, `AFPointsInFocus`, `FaceDetect`, `FaceDetectFrameSize`, `FocusMode`, `FocusPosition`, `SnapFocusDistance` |
| `Pentax::Type2` | `FocusMode` |

### PhaseOne

| ExifTool table | Tags |
|---|---|
| `PhaseOne::Main` | `AFAdjustment` |

### Qualcomm

| ExifTool table | Tags |
|---|---|
| `Qualcomm::DualCamera` | `AF_ROIHeight`, `AF_ROILeft`, `AF_ROITop`, `AF_ROIWidth` |
| `Qualcomm::Main` | `AFBoundary`, `AFCollectEndStat`, `AFEnable`, `AFFarEnd`, `AFFineSrchPoints`, `AFFineStep`, `AFFocusTime`, `AFGrossStep`, `AFMode`, `AFNearEnd`, `AFPosDefMacro`, `AFPosDefNorm`, `AFPosition`, `AFProcess`, `AFREnable`, `AFRFaster0ExpMod`, `AFRFaster0Trigger`, `AFRFaster1ExpMod`, `AFRFaster1Trigger`, `AFRFaster2ExpMod`, `AFRFaster2Trigger`, `AFRFaster3ExpMod`, `AFRFaster3Trigger`, `AFRFaster4ExpMod`, `AFRFaster4Trigger`, `AFRPossibleFrameCnt`, `AFRSlower0ExpMod`, `AFRSlower0Trigger`, `AFRSlower1ExpMod`, `AFRSlower1Trigger`, `AFRSlower2ExpMod`, `AFRSlower2Trigger`, `AFRSlower3ExpMod`, `AFRSlower3Trigger`, `AFRSlower4ExpMod`, `AFRSlower4Trigger`, `AFResetLensAfterSnap`, `AFStepsNearFar`, `AFStepsNearInfinity`, `AFTestMode`, `AFTracePositions##`, `AFTraceStats##`, `AFUndershootProtect`, `AFVfeHorzOffset`, `AFVfeHorzWidth`, `AFVfeMetricMax`, `AFVfeVertHeight`, `AFVfeVertOffset` |

### Red

| ExifTool table | Tags |
|---|---|
| `Red::Main` | `FocusDistance`, `FocusDistanceFar`, `FocusDistanceNear` |

### Ricoh

| ExifTool table | Tags |
|---|---|
| `Ricoh::FaceInfo` | `Face#Position`, `FaceDetectFrameSize`, `FacesDetected` |
| `Ricoh::Main` | `AFAreaMode`, `AFAreaXPosition`, `AFAreaXPosition1`, `AFAreaYPosition`, `AFAreaYPosition1`, `AFStatus`, `FocusMode` |

### Samsung

| ExifTool table | Tags |
|---|---|
| `Samsung::Type2` | `FaceDetect` |

### Sanyo

| ExifTool table | Tags |
|---|---|
| `Sanyo::FaceInfo` | `FacePosition`, `FacesDetected` |
| `Sanyo::Main` | `ManualFocusDistance` |

### Sigma

| ExifTool table | Tags |
|---|---|
| `Sigma::Main` | `AFMode`, `AFPoint`, `FocusSetting` |

### SigmaRaw

| ExifTool table | Tags |
|---|---|
| `SigmaRaw::Properties` | `AFArea`, `AFInFocus`, `Focus`, `FocusMode` |

### Sony

| ExifTool table | Tags |
|---|---|
| `Sony::AFInfo` | `AFAreaMode`, `AFMicroAdj`, `AFPoint`, `AFPointAtShutterRelease`, `AFPointInFocus`, `AFPointsUsed`, `AFStatusActiveSensor`, `AFType`, `FocusMode` |
| `Sony::AFStatus15` | `AFStatusBottomHorizontal`, `AFStatusBottomVertical`, `AFStatusCenterHorizontal`, `AFStatusCenterVertical`, `AFStatusFarLeft`, `AFStatusFarRight`, `AFStatusLeft`, `AFStatusLower-left`, `AFStatusLower-middle`, `AFStatusLower-right`, `AFStatusNearLeft`, `AFStatusNearRight`, `AFStatusRight`, `AFStatusTopHorizontal`, `AFStatusTopVertical`, `AFStatusUpper-left`, `AFStatusUpper-middle`, `AFStatusUpper-right` |
| `Sony::AFStatus19` | `AFStatusBottomHorizontal`, `AFStatusBottomVertical`, `AFStatusCenterHorizontal`, `AFStatusCenterVertical`, `AFStatusFarLeftHorizontal`, `AFStatusFarLeftVertical`, `AFStatusFarRightHorizontal`, `AFStatusFarRightVertical`, `AFStatusLeftHorizontal`, `AFStatusLeftVertical`, `AFStatusLower-leftHorizontal`, `AFStatusLower-leftVertical`, `AFStatusLower-middle`, `AFStatusLower-rightHorizontal`, `AFStatusLower-rightVertical`, `AFStatusLowerFarLeft`, `AFStatusLowerFarRight`, `AFStatusNearLeft`, `AFStatusNearRight`, `AFStatusRightHorizontal`, `AFStatusRightVertical`, `AFStatusTopHorizontal`, `AFStatusTopVertical`, `AFStatusUpper-leftHorizontal`, `AFStatusUpper-leftVertical`, `AFStatusUpper-middle`, `AFStatusUpper-rightHorizontal`, `AFStatusUpper-rightVertical`, `AFStatusUpperFarLeft`, `AFStatusUpperFarRight` |
| `Sony::AFStatus79` | `AFStatus_##_*` |
| `Sony::CameraInfo` | `AFMicroAdjMode`, `AFMicroAdjRegisteredLenses`, `AFMicroAdjValue`, `AFPoint`, `AFPointSelected`, `AFStatusActiveSensor`, `AFStatusBottom`, `AFStatusBottomAssist-left`, `AFStatusBottomAssist-right`, `AFStatusCenter-10`, `AFStatusCenter-11`, `AFStatusCenter-12`, `AFStatusCenter-14`, `AFStatusCenter-7`, `AFStatusCenter-9`, `AFStatusCenter-horizontal`, `AFStatusCenter-vertical`, `AFStatusCenterF2-8`, `AFStatusFarLeft`, `AFStatusFarRight`, `AFStatusLeft`, `AFStatusLower-left`, `AFStatusLower-right`, `AFStatusRight`, `AFStatusTop`, `AFStatusTopAssist-left`, `AFStatusTopAssist-right`, `AFStatusUpper-left`, `AFStatusUpper-right`, `FocusModeSetting` |
| `Sony::CameraInfo2` | `AFPoint`, `AFPointSelected`, `AFStatusActiveSensor`, `AFStatusBottom`, `AFStatusBottom-left`, `AFStatusBottom-right`, `AFStatusCenterHorizontal`, `AFStatusCenterVertical`, `AFStatusLeft`, `AFStatusMiddleHorizontal`, `AFStatusRight`, `AFStatusTop`, `AFStatusTop-left`, `AFStatusTop-right`, `FocusModeSetting` |
| `Sony::CameraInfo3` | `AFPoint`, `AFPointSelected`, `AFStatusActiveSensor`, `AFStatusBottom`, `AFStatusBottom-left`, `AFStatusBottom-right`, `AFStatusCenterHorizontal`, `AFStatusCenterVertical`, `AFStatusLeft`, `AFStatusMiddleHorizontal`, `AFStatusRight`, `AFStatusTop`, `AFStatusTop-left`, `AFStatusTop-right`, `FocusMode`, `FocusStatus` |
| `Sony::CameraSettings` | `AFAreaMode`, `AFIlluminator`, `AFPointSetting`, `AFWithShutter`, `FocusMode`, `FocusModeSetting`, `FocusModeSwitch`, `FocusStatus` |
| `Sony::CameraSettings2` | `AFAreaMode`, `AFPointSetting`, `FocusMode`, `FocusModeSetting`, `FocusStatus` |
| `Sony::CameraSettings3` | `AFAreaMode`, `AFButtonPressed`, `FaceDetection`, `FocusModeSetting`, `LiveViewFocusMode` |
| `Sony::FaceInfo` | `Face#Position`, `FacesDetected` |
| `Sony::FaceInfo1` | `Face#Position` |
| `Sony::FaceInfo2` | `Face#Position` |
| `Sony::FaceInfoA` | `Face#Position`, `FacesDetected`, `PotentialFace#Position` |
| `Sony::FocusInfo` | `FocusPosition` |
| `Sony::Main` | `AFAreaMode`, `AFAreaModeSetting`, `AFIlluminator`, `AFPointSelected`, `AFPointsUsed`, `AFTracking`, `FocusFrameSize`, `FocusLocation`, `FocusLocation2`, `FocusMode` |
| `Sony::MoreSettings` | `FaceDetection`, `FocusMode`, `FocusMode2`, `FocusPosition2` |
| `Sony::ShotInfo` | `FacesDetected` |
| `Sony::Tag900b` | `FaceDetection`, `FacesDetected` |
| `Sony::Tag9402` | `AFAreaMode`, `FocusMode`, `FocusPosition2` |
| `Sony::Tag9404b` | `FocusPosition2` |
| `Sony::Tag940a` | `AFPointsSelected` |

### XMP

| ExifTool table | Tags |
|---|---|
| `XMP::ACDSeeRegions` | `ACDSeeRegionType` |
| `XMP::aux` | `ApproximateFocusDistance` |
| `XMP::exif` | `SubjectArea`, `SubjectLocation` |
| `XMP::photoshop` | `CameraProfilesFocusDistance` |
