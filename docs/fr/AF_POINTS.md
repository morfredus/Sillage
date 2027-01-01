# Points et zones AF : ce qu'ExifTool sait lire

Version anglaise : [../en/AF_POINTS.md](../en/AF_POINTS.md).

**État : en développement (0.26.0).** Sillage lit la position pour Sony, Fujifilm, Olympus, Panasonic et les Nikon à
`AFAreaXPosition` ; seuls Sony, Fujifilm et Olympus ont été essayés sur de vrais fichiers. Canon, Pentax et les Nikon reflex : pas encore.

Source : ExifTool 13.68 (sa liste de balises `exiftool -listx -f` et les commentaires de ses modules). **Rien n'a été vérifié sur un
fichier réel.** Qu'ExifTool connaisse une balise ne veut pas dire qu'un boîtier donné l'écrit.

## Regarder un fichier

```
exiftool -a -G1 -s "-*AF*" "-*Focus*" "-Face*" "-Subject*" photo.NEF
```

## Positions exploitables, marque par marque

| Marque | Balises de position | Repère | Intérêt |
|---|---|---|---|
| Nikon (Expeed 7 : Z8, Z9, Z6III, Zf, Z5II, Z50II) | `AFAreaXPosition`, `AFAreaYPosition`, `AFAreaWidth`, `AFAreaHeight`, `AFImageWidth`, `AFImageHeight` | pixels, origine en haut à gauche | très élevé |
| Nikon (autres générations) | autres structures `AFInfo` / `AFInfo2` (voir l'annexe) | à vérifier par génération | élevé |
| Canon | `AFAreaXPositions`, `AFAreaYPositions`, `AFAreaWidths`, `AFAreaHeights`, `AFPointsInFocus`, `AFPointsSelected`, `PrimaryAFPoint`, `AFImageWidth/Height` | origine au centre ; Y vers le haut sur EOS, apparemment vers le bas sur PowerShot | très élevé |
| Sony | `FocusLocation`, `FocusLocation2`, `FocusFrameSize` | dimensions de l'image et point, à confirmer sur fichier ; ExifTool note que le centre est écrit quand la position est inconnue | très élevé, attention au faux centre |
| Fujifilm | `FocusPixel`, `AFAreaPointSize`, `AFAreaZoneSize`, `FacePositions` | pixels ; image de référence à vérifier | élevé |
| Olympus / OM System | `AFSelectedArea`, `AFFocusArea`, `AFFrameSize`, `AFPointSelected`, `AFAreas`, `FaceDetectArea` | X Y largeur hauteur dans `AFFrameSize` ; `AFPointSelected` en pourcentage ; `AFAreas` de 0 à 255 | très élevé |
| Panasonic (et certains Leica) | `AFPointPosition`, `AFAreaSize`, `Face#Position` | de 0,0 à 1,0, centre de la zone ; « none » ou « n/a » possibles | élevé |
| Pentax | `AFAreas`, `AFAreaSize`, `AFFrameSize`, `AFPointSelected`, `AFPointsInFocus` | dans `AFFrameSize` ; selon le modèle | élevé sur les modèles récents |
| Ricoh | `AFAreaXPosition`, `AFAreaYPosition` (et `...1`) | position AF manuelle, dans l'image entière (`...1` : image 1280 x 864) | partiel |
| Casio | `AFPointPosition` | deux fractions | faible |
| Minolta | `SpotFocusPointX/Y`, `AFPoint` | selon le modèle | faible |
| Apple | `SubjectArea` (EXIF), `FocusPosition`, `AFMeasuredDepth`, `AFConfidence` | `FocusPosition` concerne la mise au point, pas un point du cadre | à vérifier |
| Toute marque | EXIF `SubjectArea`, `SubjectLocation`, régions XMP (`RegionType`, `RegionFocusUsage`) | pixels ou fractions | rarement rempli |
| Sigma, Samsung, Sanyo, Kodak, DJI, GoPro, autres | nom de point, mode ou visages seulement (voir l'annexe) | sans objet | faible |

## Nikon Expeed 7 en détail (`AFInfo2V0400`)

| Balise | Contenu |
|---|---|
| `AFDetectionMethod` | phase, contraste ou hybride |
| `AFAreaMode` | mode de zone au déclenchement : sélectif, ponctuel, large S/L/C1/C2, zone auto, dynamique S/M/L, suivi 3D |
| `AFCoordinatesAvailable` | indique si les coordonnées ou la liste des points sont remplies |
| `AFPointsUsed` | zone auto et suivi 3D, tant que le boîtier n'a pas de cible ; jamais en même temps que les coordonnées |
| `AFImageWidth`, `AFImageHeight` | repère des coordonnées |
| `AFAreaXPosition`, `AFAreaYPosition` | position de la zone |
| `AFAreaWidth`, `AFAreaHeight` | taille de la zone |
| `FocusPositionHorizontal/Vertical` | position en « cases » (C, gauche, haut...), recalculée par ExifTool avec des diviseurs en partie estimés |
| `FocusResult` | `Focus` ou `Out of Focus` ; en mise au point manuelle, reflète le témoin du viseur |

## Constats sur des fichiers réels

Lu le 2026-12-31 avec ExifTool 13.68 sur des fichiers d'exemple.

| Boîtier | Prises | Constat |
|---|---|---|
| Sony ILCE-7CM2 | 5 | `FocusLocation` = largeur hauteur X Y (7008 4672 ...), `FocusFrameSize` 1073x808 ; sur les verticales, le repère reste celui du capteur (paysage) |
| Fujifilm X100VI | 7 | `FocusPixel` rapporté à `ExifImageWidth/Height` : 4416 x 2944 en RAF, 7728 x 5152 en JPG ; un JPG vertical réenregistré a ses dimensions inversées, pas le point ; toutes au centre |
| Olympus E-M5 Mark II | 4 | `AFPointSelected` en pourcentage (3 au centre), une prise sans position |
| Nikon D7200 | 6 | nom du collimateur seulement (`AFPointsUsed` : C6, D3, D5) |

Aucun fichier Nikon Z, Canon, Panasonic ni Pentax. Les repères hors centre restent à confirmer par la personne qui a pris les photos.

## Ce que Sillage pourrait en faire

- Une carte des positions AF, filtrable par boîtier, objectif, focale, contexte, période.
- La répartition des modes de zone et des méthodes de détection.
- La taille de la zone rapportée à l'image.
- La part de photos marquées « hors focus », sans en déduire qu'elles sont floues.

## Limites et points à régler

- La position de la zone AF n'est pas l'endroit net de la photo ; la mise au point puis le recadrage donne un centre trompeur.
- Stocker la position en fraction de l'image (`X / AFImageWidth`), pas en pixels.
- Photos verticales : le repère suit-il le capteur ou l'image redressée ? À vérifier.
- Modes DX et recadrés : repère à vérifier.
- Nouvelles balises à ajouter à la liste de `providers/exiftool/src/exiftool.cpp`, puis réindexation.
- Essais : une dizaine de fichiers originaux par marque, avec des points connus et différents.

## Annexe : toutes les balises liées à l'AF connues d'ExifTool

Extraction automatique des noms en `AF*`, `*Focus*`, visages et sujet. Elle contient aussi des réglages de menu (NikonCustom,
CanonCustom), des distances de mise au point et des données de calibration (Qualcomm) qui ne sont pas des positions.
`#` remplace un numéro.

### APP12

| Table ExifTool | Tags |
|---|---|
| `APP12::PictureInfo` | `FocusMode`, `FocusPos` |

### Apple

| Table ExifTool | Tags |
|---|---|
| `Apple::Main` | `AFConfidence`, `AFMeasuredDepth`, `AFPerformance`, `AFStable`, `FocusDistanceRange`, `FocusPosition` |

### Canon

| Table ExifTool | Tags |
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

| Table ExifTool | Tags |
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

| Table ExifTool | Tags |
|---|---|
| `Casio::FaceInfo1` | `Face#Position`, `FaceDetectFrameSize`, `FacesDetected` |
| `Casio::FaceInfo2` | `Face#Position`, `FaceDetectFrameSize`, `FacesDetected` |
| `Casio::Main` | `AFPoint`, `FocusMode` |
| `Casio::Type2` | `AFMode`, `AFPointPosition`, `FacesDetected`, `FocusMode` |

### Composite

| Table ExifTool | Tags |
|---|---|
| `Composite` | `AutoFocus`, `FocusDistance`, `FocusDistance2` |

### DICOM

| Table ExifTool | Tags |
|---|---|
| `DICOM::Main` | `DepthsOfFocus`, `FocusDepth`, `FocusMethod`, `SoftTissueFocusThermalIndex`, `SubjectArea`, `SubjectLocation`, `XFocusCenter`, `YFocusCenter` |

### DJI

| Table ExifTool | Tags |
|---|---|
| `DJI::Info` | `AFDebugInfo` |

### Exif

| Table ExifTool | Tags |
|---|---|
| `Exif::Main` | `SubjectArea`, `SubjectLocation` |

### FLIR

| Table ExifTool | Tags |
|---|---|
| `FLIR::CameraInfo` | `FocusDistance`, `FocusStepCount` |

### FlashPix

| Table ExifTool | Tags |
|---|---|
| `FlashPix::ImageInfo` | `SubjectLocation` |

### FujiFilm

| Table ExifTool | Tags |
|---|---|
| `FujiFilm::AFCSettings` | `AF-CSetting`, `AF-CSpeedTrackingSensitivity`, `AF-CTrackingSensitivity`, `AF-CZoneAreaSwitching` |
| `FujiFilm::FaceRecInfo` | `Face#Birthday`, `Face#Category`, `Face#Name` |
| `FujiFilm::FocusSettings` | `AFAreaMode`, `AFAreaPointSize`, `AFAreaZoneSize`, `FocusMode2` |
| `FujiFilm::Main` | `AFMode`, `FacePositions`, `FacesDetected`, `FocusMode`, `FocusPixel`, `FocusWarning` |
| `FujiFilm::PrioritySettings` | `AF-CPriority`, `AF-SPriority` |

### GoPro

| Table ExifTool | Tags |
|---|---|
| `GoPro::GPMF` | `FaceDetected` |

### H264

| Table ExifTool | Tags |
|---|---|
| `H264::Camera1` | `Focus` |

### Kandao

| Table ExifTool | Tags |
|---|---|
| `Kandao::Main` | `AF_FN` |

### Kodak

| Table ExifTool | Tags |
|---|---|
| `Kodak::IFD` | `AFMode`, `FocusEdgeMap`, `FocusMode` |
| `Kodak::Main` | `FocusMode` |
| `Kodak::TextualInfo` | `AFMode` |

### MIE

| Table ExifTool | Tags |
|---|---|
| `MIE::Camera` | `FocusMode` |
| `MIE::Lens` | `FocusDistance` |

### MWG

| Table ExifTool | Tags |
|---|---|
| `MWG::Regions` | `RegionFocusUsage`, `RegionType` |

### MXF

| Table ExifTool | Tags |
|---|---|
| `MXF::Main` | `AFDAndBarData` |

### Minolta

| Table ExifTool | Tags |
|---|---|
| `Minolta::CameraInfoA100` | `AFAreaMode`, `AFMode`, `AFPoint`, `AFSensorActive`, `AFStatusActiveSensor`, `AFStatusBottom`, `AFStatusBottom-left`, `AFStatusBottom-right`, `AFStatusCenterHorizontal`, `AFStatusCenterVertical`, `AFStatusLeft`, `AFStatusMiddleHorizontal`, `AFStatusRight`, `AFStatusTop`, `AFStatusTop-left`, `AFStatusTop-right`, `FocusLocked` |
| `Minolta::CameraSettings` | `FocusArea`, `FocusDistance`, `FocusMode`, `SpotFocusPointX`, `SpotFocusPointY`, `WideFocusZone` |
| `Minolta::CameraSettings7D` | `AFPoints`, `FocusMode` |
| `Minolta::CameraSettingsA100` | `AFAreaIllumination`, `AFAreaMode`, `AFAssist`, `AFPointSelected`, `FocusHoldButton`, `FocusMode`, `FocusModeSwitch` |
| `Minolta::WBInfoA100` | `FocusDistance` |

### Nikon

| Table ExifTool | Tags |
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

| Table ExifTool | Tags |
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

| Table ExifTool | Tags |
|---|---|
| `NikonSettings::Main` | `AF-AssistIlluminator`, `AF-CPrioritySel`, `AF-OnButton`, `AF-SPrioritySel`, `AFActivation`, `AFAreaMode`, `AFPointSel`, `AutoFocusModeRestrictions`, `FocusPeakingHighlightColor`, `FocusPeakingLevel`, `FocusPointBrightness`, `FocusPointPersistence`, `FocusPointSelectionSpeed`, `FocusPointWrap`, `ManualFocusPointIllumination`, `ManualFocusRingInAFMode`, `RecallShootFuncFocusTracking`, `ReverseFocusRing`, `SaveFocus`, `Three-DTrackingFaceDetection` |

### Olympus

| Table ExifTool | Tags |
|---|---|
| `Olympus::AFTargetInfo` | `AFFocusArea`, `AFFrameSize`, `AFSelectedArea` |
| `Olympus::CameraSettings` | `AFAreas`, `AFFineTune`, `AFFineTuneAdj`, `AFPointSelected`, `AFSearch`, `AFTargetInfo`, `FocusBracketStepSize`, `FocusMode`, `FocusProcess` |
| `Olympus::FocusInfo` | `AFPoint`, `AFPointDetails`, `AutoFocus`, `FocusDistance`, `FocusInfoVersion`, `FocusStepCount`, `FocusStepInfinity`, `FocusStepNear` |
| `Olympus::ImageProcessing` | `FaceDetectArea`, `FaceDetectFrameCrop`, `FaceDetectFrameSize`, `FacesDetected` |
| `Olympus::Main` | `AFResult`, `FocusMode`, `FocusRange`, `FocusStepCount`, `FocusStepInfinity`, `FocusStepNear`, `ManualFocusDistance` |

### OpenEXR

| Table ExifTool | Tags |
|---|---|
| `OpenEXR::Main` | `FocusDistance` |

### Panasonic

| Table ExifTool | Tags |
|---|---|
| `Panasonic::FaceDetInfo` | `Face#Position`, `NumFacePositions` |
| `Panasonic::FaceRecInfo` | `RecognizedFace#Age`, `RecognizedFace#Name`, `RecognizedFace#Position` |
| `Panasonic::FocusInfo` | `FocusDistance` |
| `Panasonic::Leica6` | `FocusDistance` |
| `Panasonic::Leica9` | `FocusDistance` |
| `Panasonic::Main` | `AFAreaMode`, `AFAreaSize`, `AFAssistLamp`, `AFPointPosition`, `AFSubjectDetection`, `DarkFocusEnvironment`, `FacesDetected`, `FocusBracket`, `FocusMode`, `PostFocusMerging` |

### PanasonicRaw

| Table ExifTool | Tags |
|---|---|
| `PanasonicRaw::CameraIFD` | `FacesDetected`, `FocusStepCount`, `FocusStepNear` |

### Pentax

| Table ExifTool | Tags |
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

| Table ExifTool | Tags |
|---|---|
| `PhaseOne::Main` | `AFAdjustment` |

### Qualcomm

| Table ExifTool | Tags |
|---|---|
| `Qualcomm::DualCamera` | `AF_ROIHeight`, `AF_ROILeft`, `AF_ROITop`, `AF_ROIWidth` |
| `Qualcomm::Main` | `AFBoundary`, `AFCollectEndStat`, `AFEnable`, `AFFarEnd`, `AFFineSrchPoints`, `AFFineStep`, `AFFocusTime`, `AFGrossStep`, `AFMode`, `AFNearEnd`, `AFPosDefMacro`, `AFPosDefNorm`, `AFPosition`, `AFProcess`, `AFREnable`, `AFRFaster0ExpMod`, `AFRFaster0Trigger`, `AFRFaster1ExpMod`, `AFRFaster1Trigger`, `AFRFaster2ExpMod`, `AFRFaster2Trigger`, `AFRFaster3ExpMod`, `AFRFaster3Trigger`, `AFRFaster4ExpMod`, `AFRFaster4Trigger`, `AFRPossibleFrameCnt`, `AFRSlower0ExpMod`, `AFRSlower0Trigger`, `AFRSlower1ExpMod`, `AFRSlower1Trigger`, `AFRSlower2ExpMod`, `AFRSlower2Trigger`, `AFRSlower3ExpMod`, `AFRSlower3Trigger`, `AFRSlower4ExpMod`, `AFRSlower4Trigger`, `AFResetLensAfterSnap`, `AFStepsNearFar`, `AFStepsNearInfinity`, `AFTestMode`, `AFTracePositions##`, `AFTraceStats##`, `AFUndershootProtect`, `AFVfeHorzOffset`, `AFVfeHorzWidth`, `AFVfeMetricMax`, `AFVfeVertHeight`, `AFVfeVertOffset` |

### Red

| Table ExifTool | Tags |
|---|---|
| `Red::Main` | `FocusDistance`, `FocusDistanceFar`, `FocusDistanceNear` |

### Ricoh

| Table ExifTool | Tags |
|---|---|
| `Ricoh::FaceInfo` | `Face#Position`, `FaceDetectFrameSize`, `FacesDetected` |
| `Ricoh::Main` | `AFAreaMode`, `AFAreaXPosition`, `AFAreaXPosition1`, `AFAreaYPosition`, `AFAreaYPosition1`, `AFStatus`, `FocusMode` |

### Samsung

| Table ExifTool | Tags |
|---|---|
| `Samsung::Type2` | `FaceDetect` |

### Sanyo

| Table ExifTool | Tags |
|---|---|
| `Sanyo::FaceInfo` | `FacePosition`, `FacesDetected` |
| `Sanyo::Main` | `ManualFocusDistance` |

### Sigma

| Table ExifTool | Tags |
|---|---|
| `Sigma::Main` | `AFMode`, `AFPoint`, `FocusSetting` |

### SigmaRaw

| Table ExifTool | Tags |
|---|---|
| `SigmaRaw::Properties` | `AFArea`, `AFInFocus`, `Focus`, `FocusMode` |

### Sony

| Table ExifTool | Tags |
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

| Table ExifTool | Tags |
|---|---|
| `XMP::ACDSeeRegions` | `ACDSeeRegionType` |
| `XMP::aux` | `ApproximateFocusDistance` |
| `XMP::exif` | `SubjectArea`, `SubjectLocation` |
| `XMP::photoshop` | `CameraProfilesFocusDistance` |
