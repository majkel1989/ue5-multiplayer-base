#include "MultiplayerBaseMovement.h"

#include "GameFramework/Character.h"
#include "Rules/BoostRules.h"

namespace
{
	/** The EBoost bits travel in the four bits of a move that the engine leaves to the game. */
	constexpr int32 BoostShift = 4;
	constexpr uint8 BoostBits = static_cast<uint8>(EBoost::Speed) | static_cast<uint8>(EBoost::Jump);
	static_assert(1 << BoostShift == FSavedMove_Character::FLAG_Custom_0);

	/** A move that remembers which boosts it was made with, for the host and for playing it again. */
	class FBoostedMove : public FSavedMove_Character
	{
	public:
		virtual void Clear() override
		{
			FSavedMove_Character::Clear();
			Boosts = 0;
		}

		virtual void SetMoveFor(ACharacter* Character, float InDeltaTime, FVector const& NewAccel,
			FNetworkPredictionData_Client_Character& ClientData) override
		{
			FSavedMove_Character::SetMoveFor(Character, InDeltaTime, NewAccel, ClientData);
			Boosts = CastChecked<UMultiplayerBaseMovement>(Character->GetCharacterMovement())->BoostsInUse();
		}

		virtual uint8 GetCompressedFlags() const override
		{
			return FSavedMove_Character::GetCompressedFlags() | (Boosts << BoostShift);
		}

		virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const override
		{
			return Boosts == static_cast<const FBoostedMove*>(NewMove.Get())->Boosts &&
				   FSavedMove_Character::CanCombineWith(NewMove, Character, MaxDelta);
		}

	private:
		uint8 Boosts = 0;
	};

	class FBoostPredictionData : public FNetworkPredictionData_Client_Character
	{
	public:
		using FNetworkPredictionData_Client_Character::FNetworkPredictionData_Client_Character;

		virtual FSavedMovePtr AllocateNewMove() override
		{
			return MakeShared<FBoostedMove>();
		}
	};
} // namespace

void UMultiplayerBaseMovement::UseBoosts(uint8 Boosts)
{
	InUse = Boosts;
}

float UMultiplayerBaseMovement::GetMaxSpeed() const
{
	const bool bFaster = (InUse & static_cast<uint8>(EBoost::Speed)) != 0;
	return Super::GetMaxSpeed() * (bFaster ? FBoostRules::SpeedFactor : 1.0f);
}

bool UMultiplayerBaseMovement::DoJump(bool bReplayingMoves, float DeltaTime)
{
	const bool bHigher = (InUse & static_cast<uint8>(EBoost::Jump)) != 0;
	const TGuardValue<float> TakeOff(JumpZVelocity, JumpZVelocity * (bHigher ? FBoostRules::JumpFactor : 1.0f));
	return Super::DoJump(bReplayingMoves, DeltaTime);
}

void UMultiplayerBaseMovement::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);

	// On the host this is a client's word, which counts only for what the host granted (FR-12.c). On a client it
	// is one of its own moves, played again after a correction.
	const uint8 Boosts = (Flags >> BoostShift) & BoostBits;
	InUse = CharacterOwner && CharacterOwner->HasAuthority() ? Boosts & Allowed : Boosts;
}

bool UMultiplayerBaseMovement::ClientUpdatePositionAfterServerUpdate()
{
	// Playing old moves again sets the boosts they were made with; the next move uses today's.
	const TGuardValue<uint8> Current(InUse, InUse);
	return Super::ClientUpdatePositionAfterServerUpdate();
}

FNetworkPredictionData_Client* UMultiplayerBaseMovement::GetPredictionData_Client() const
{
	if (!ClientPredictionData)
	{
		const_cast<UMultiplayerBaseMovement*>(this)->ClientPredictionData = new FBoostPredictionData(*this);
	}
	return ClientPredictionData;
}
