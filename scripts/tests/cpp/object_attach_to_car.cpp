// Harness for test_object_attach_to_car.py: the real CObject::AttachObjectToEntity,
// DettachObjectFromEntity and PositionAttachedObject (stories/src/objects/Object.cpp)
// are pasted in at METHODS. PS2: 0x221b70, 0x221c30, 0x221c40.
#include "stubs.h"
#include "scenarios.h"

static inline CVector &operator+=(CVector &a, const CVector &b) { a.x += b.x; a.y += b.y; a.z += b.z; return a; }

struct CMatrix {
	CVector right, forward, up, pos;
	CMatrix() : right(1.0f, 0.0f, 0.0f), forward(0.0f, 1.0f, 0.0f), up(0.0f, 0.0f, 1.0f) {}
	CVector &GetPosition() { return pos; }
	const CVector &GetPosition() const { return pos; }
};

static CVector Multiply3x3(const CMatrix &m, const CVector &v) { return m.right * v.x + m.forward * v.y + m.up * v.z; }

enum { ENTITY_TYPE_NOTHING, ENTITY_TYPE_BUILDING, ENTITY_TYPE_VEHICLE, ENTITY_TYPE_PED, ENTITY_TYPE_OBJECT };

struct CEntity {
	CMatrix m_matrix;
	int m_type;
	CEntity **refs[8];
	int numRefs;
	bool bIsStatic;
	CEntity(int type) : m_type(type), numRefs(0), bIsStatic(false) {}
	virtual ~CEntity() {}
	CMatrix &GetMatrix() { return m_matrix; }
	bool IsVehicle() const { return m_type == ENTITY_TYPE_VEHICLE; }
	bool IsObject() const { return m_type == ENTITY_TYPE_OBJECT; }
	bool GetIsStatic() const { return bIsStatic; }
	void SetIsStatic(bool state) { bIsStatic = state; }
	void RegisterReference(CEntity **pent) {
		for (int i = 0; i < numRefs; i++)
			if (refs[i] == pent) return;
		assert(numRefs < 8);
		refs[numRefs++] = pent;
	}
	void CleanUpOldReference(CEntity **pent) {
		for (int i = 0; i < numRefs; i++)
			if (refs[i] == pent) { refs[i] = refs[--numRefs]; return; }
	}
	// What ~CEntity does through CEntity::ResolveReferences.
	void ResolveReferences() {
		for (int i = 0; i < numRefs; i++)
			if (*refs[i] == this) *refs[i] = nil;
		numRefs = 0;
	}
};

struct CPhysical : CEntity {
	CVector m_vecMoveSpeed, m_vecTurnSpeed;
	bool onMovingList;
	int removeAndAddCalls;
	CPhysical(int type) : CEntity(type), onMovingList(false), removeAndAddCalls(0) {}
	void AddToMovingList() { onMovingList = true; }
	void RemoveAndAdd() { removeAndAddCalls++; }
};

struct CVehicle : CPhysical {
	CVehicle() : CPhysical(ENTITY_TYPE_VEHICLE) {}
};

struct CObject : CPhysical {
	CEntity *m_pCollidingEntity;
	CEntity *m_pAttachedTo;
	CVector m_vecAttachOffset;
	CObject() : CPhysical(ENTITY_TYPE_OBJECT), m_pCollidingEntity(nil), m_pAttachedTo(nil) { bIsStatic = true; }
	void AttachObjectToEntity(CEntity *entity, const CVector &offset);
	void DettachObjectFromEntity(void);
	void PositionAttachedObject(void);
};

/*@METHODS@*/

static bool Near(const CVector &a, const CVector &b) { return Abs(a.x - b.x) < 1e-4f && Abs(a.y - b.y) < 1e-4f && Abs(a.z - b.z) < 1e-4f; }

// DONH5 van, turned 90 degrees left: its forward axis points along world -x.
static void SetupVan(CVehicle &van) {
	van.m_matrix.right = CVector(0.0f, 1.0f, 0.0f);
	van.m_matrix.forward = CVector(-1.0f, 0.0f, 0.0f);
	van.m_matrix.up = CVector(0.0f, 0.0f, 1.0f);
	van.m_matrix.pos = CVector(10.0f, 20.0f, 5.0f);
}

static void SetupBomb(CObject &bomb) { bomb.m_matrix.pos = CVector(0.0f, 0.0f, 99.0f); }

static void attach_places_and_unstatics() {
	CVehicle van;
	SetupVan(van);
	CObject bomb;
	SetupBomb(bomb);
	bomb.AttachObjectToEntity(&van, CVector(0.1f, -2.0f, -0.4f));
	assert(bomb.m_pAttachedTo == &van);
	assert(bomb.m_pCollidingEntity == &van);
	assert(Near(bomb.m_matrix.pos, CVector(12.0f, 20.1f, 4.6f)));
	assert(Near(bomb.m_matrix.right, van.m_matrix.right));
	assert(Near(bomb.m_matrix.forward, van.m_matrix.forward));
	assert(Near(bomb.m_matrix.up, van.m_matrix.up));
	assert(!bomb.GetIsStatic());
	assert(bomb.onMovingList);
	assert(bomb.removeAndAddCalls == 1);
	assert(van.numRefs == 1 && van.refs[0] == &bomb.m_pAttachedTo);
}

static void attach_null_does_nothing() {
	CObject bomb;
	SetupBomb(bomb);
	bomb.AttachObjectToEntity(nil, CVector(0.1f, -2.0f, -0.4f));
	assert(bomb.m_pAttachedTo == nil);
	assert(bomb.m_pCollidingEntity == nil);
	assert(bomb.GetIsStatic());
	assert(!bomb.onMovingList);
	assert(Near(bomb.m_matrix.pos, CVector(0.0f, 0.0f, 99.0f)));
}

static void attach_twice_one_reference() {
	CVehicle van;
	SetupVan(van);
	CObject bomb;
	bomb.AttachObjectToEntity(&van, CVector(0.1f, -2.0f, -0.4f));
	bomb.AttachObjectToEntity(&van, CVector(0.2f, -1.5f, -0.4f));
	assert(van.numRefs == 1);
	assert(Near(bomb.m_matrix.pos, CVector(11.5f, 20.2f, 4.6f)));
}

static void attach_to_second_car_releases_first() {
	CVehicle van, other;
	SetupVan(van);
	SetupVan(other);
	CObject bomb;
	bomb.AttachObjectToEntity(&van, CVector(0.1f, -2.0f, -0.4f));
	bomb.AttachObjectToEntity(&other, CVector(0.1f, -2.0f, -0.4f));
	assert(van.numRefs == 0);
	assert(other.numRefs == 1 && other.refs[0] == &bomb.m_pAttachedTo);
	assert(bomb.m_pAttachedTo == &other);
}

static void car_deleted_stops_following() {
	CVehicle van;
	SetupVan(van);
	CObject bomb;
	bomb.AttachObjectToEntity(&van, CVector(0.1f, -2.0f, -0.4f));
	van.ResolveReferences();
	assert(bomb.m_pAttachedTo == nil);
	bomb.m_matrix.pos = CVector(100.0f, 200.0f, 10.0f);
	bomb.PositionAttachedObject();
	assert(Near(bomb.m_matrix.pos, CVector(100.0f, 200.0f, 10.0f)));
}

static void follows_vehicle_and_copies_speed() {
	CVehicle van;
	SetupVan(van);
	CObject bomb;
	bomb.AttachObjectToEntity(&van, CVector(0.1f, -2.0f, -0.4f));
	// The van drives on and turns back to face world +y.
	van.m_matrix.right = CVector(1.0f, 0.0f, 0.0f);
	van.m_matrix.forward = CVector(0.0f, 1.0f, 0.0f);
	van.m_matrix.pos = CVector(30.0f, 40.0f, 6.0f);
	van.m_vecMoveSpeed = CVector(0.5f, 0.25f, 0.0f);
	van.m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.01f);
	bomb.PositionAttachedObject();
	assert(Near(bomb.m_matrix.pos, CVector(30.1f, 38.0f, 5.6f)));
	assert(Near(bomb.m_matrix.forward, CVector(0.0f, 1.0f, 0.0f)));
	assert(Near(bomb.m_vecMoveSpeed, van.m_vecMoveSpeed));
	assert(Near(bomb.m_vecTurnSpeed, van.m_vecTurnSpeed));
	assert(bomb.removeAndAddCalls == 2);
}

static void detach_clears() {
	CVehicle van;
	SetupVan(van);
	CObject bomb;
	bomb.AttachObjectToEntity(&van, CVector(0.1f, -2.0f, -0.4f));
	bomb.DettachObjectFromEntity();
	assert(bomb.m_pAttachedTo == nil);
	assert(bomb.m_pCollidingEntity == nil);
	assert(van.numRefs == 0);
	// The script now places the bomb at the house; the van must no longer move it.
	bomb.m_matrix.pos = CVector(100.0f, 200.0f, 10.0f);
	van.m_matrix.pos = CVector(0.0f, 0.0f, 0.0f);
	bomb.PositionAttachedObject();
	assert(Near(bomb.m_matrix.pos, CVector(100.0f, 200.0f, 10.0f)));
}

static void detach_unattached_noop() {
	CObject bomb;
	SetupBomb(bomb);
	bomb.DettachObjectFromEntity();
	assert(bomb.m_pAttachedTo == nil);
	assert(Near(bomb.m_matrix.pos, CVector(0.0f, 0.0f, 99.0f)));
}

int main(int argc, char **argv) {
	SCENARIOS_BEGIN
	SCENARIO(attach_places_and_unstatics)
	SCENARIO(attach_null_does_nothing)
	SCENARIO(attach_twice_one_reference)
	SCENARIO(attach_to_second_car_releases_first)
	SCENARIO(car_deleted_stops_following)
	SCENARIO(follows_vehicle_and_copies_speed)
	SCENARIO(detach_clears)
	SCENARIO(detach_unattached_noop)
	SCENARIOS_END
}
