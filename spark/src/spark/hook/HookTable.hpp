// X-Macro for declaring hooks.

#ifndef HOOK
#define HOOK(Name, Ret, Offset, ...)
#endif

HOOK( LoadCheckpoint, void, 0xBE8A64U )
HOOK( UpdateCamera, void, 0xB14380U, float /*dt*/ )
HOOK( UpdatePlayerControls, void, 0xA9A8A4U, float*, float* )
HOOK( UpdatePlayerControlsAndLook, void, 0xA997B8U, float, uint32_t /*tickBudget*/ )
HOOK( RenderFPVModel, void, 0xB275B8U )
HOOK( UpdateAllEntities, void, 0xB35654U )
HOOK( UpdateEntity, uint64_t, 0xB3A06CU, uint32_t /*entityHandle*/ )
HOOK( UpdateWorldBones, void, 0xB3A614U, uint32_t /*entityHandle*/ )
HOOK( RenderEntityModels, void, 0xB48C90U, uint32_t* /*entityHandleScratch*/ )
HOOK( RenderEntity, void, 0xB48CD0U, Engine::RenderEntityRequest* )
HOOK( RenderBSPAlbedo, void, 0xC76CD0U )
HOOK( TryPickInteractable, void, 0xAD559CU, uint16_t, int16_t, uint32_t /*entityHandle*/, int16_t )
HOOK( UpdateFlareTransform, void, 0xBE7D70U, uint32_t /*flareHandle*/ )
HOOK( SpawnObject, uint32_t, 0xB35FD4U, Engine::SpawnObjectArgs*, uint32_t /*flags*/, uint64_t, uint64_t )
HOOK( DamageEntity, void, 0xB9EA28U, Engine::DamageEvent* /*event*/, uint32_t /*entityHandle*/, uint16_t, uint16_t, int16_t /*hitBoneIndex*/, uint64_t )
HOOK( ConsoleReportError, void, 0xB20CDCU, const char* /*source*/, const char* /*category*/, const char* /*message*/, const char* /*location*/ )
HOOK( SoundImpulseStart, void, 0xB32F00U, uint32_t /*soundTagHandle*/, uint32_t /*sourceEntityHandle*/, float /*scale*/ )
HOOK( ObjectSetScale, void, 0xB3BF34U, uint32_t /*entityHandle*/, float /*scale*/, int16_t /*frames*/ )
HOOK( RenderPassenger, void, 0xB48F60U, uint64_t, uint16_t* /*param_2*/, uint32_t /*entityHandle*/ )
HOOK( EntityVsEntityCollision, void, 0xB92130U, uint32_t /*flags*/, uint32_t /*otherEntityHandle*/, Vec3* /*pos*/, float /*radius*/, float /*param_5*/, float /*param_6*/, uint32_t /*entityHandle*/, void* /*p8*/)
HOOK( ApplyInverseKinematics, void, 0xB3874CU, uint32_t /*entityHandle*/, char* /*markerName*/, uint32_t /*targetEntityHandle*/, char* /*targetMarkerName*/, Engine::Transform* /*boneTransforms*/ )
HOOK( TextureCacheStartLoadingBitmap, uint64_t, 0xB52104U, Engine::Map::BitmapData* /*bitmapData*/ )
HOOK( CacheReadFile, short, 0xB7EC40U, uint64_t /*param_1*/, long /*dataOffset*/, uint32_t /*dataSize*/, void* /*buffer*/, bool** /*finishedOut*/, uint32_t /*bytesRead*/, int /*cacheFileId*/ )
HOOK( DrawModelPart, void, 0xBF5D18U, Engine::IndexBufferSlice* /*indices*/, uint64_t /*param_2*/, int /*remainingPrimitivesToDraw*/, Engine::VertexBufferSlice* /*vertices*/ )
HOOK( LoadGame, uint64_t, 0xB8AD0U, char /*param_1, typically "hcexGameStateRevert"*/ )
HOOK( SaveGame, void, 0xACD87CU )
HOOK( HandlePlayerEquipmentCollision, BOOL, 0xB08ABCU, uint32_t /*bipedHandle*/, uint32_t /*equipmentHandle*/ )

// Unused:
// HOOK( UpdateCollision, uint16_t, 0xB93720U, int /*isPlayer*/, uint64_t /*param_2*/, float* /*param_3*/, float* /*param_4*/, float /*param_5*/, float /*param_6*/, uint32_t /*entityHandle*/, float* /*param_8*/, uint64_t* /*param_9*/, uint16_t, uint64_t* )
