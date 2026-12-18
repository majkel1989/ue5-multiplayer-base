#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"

/** What the start screen decides without a world: typed addresses and what to say when joining fails. */
struct FJoinRules
{
	/** The port a host listens on when none is typed. */
	static constexpr int32 DefaultPort = 7777;

	/**
	 * Takes an IPv4 address or a dotted host name, with an optional port. OutAddress always carries the port:
	 * the engine would read a bare word as a map. Anything else is refused, so that nothing typed can add
	 * travel options.
	 */
	static bool ParseAddress(const FString& Typed, FString& OutAddress);

	/** Why joining or staying failed, in words for the player. bJoining is true until the host let us in. */
	static FString FailureMessage(
		ENetworkFailure::Type Type, const FString& Error, bool bJoining, const FString& Address);

	/** What the host tells the others to type. Leaves out addresses that no other machine can reach. */
	static FString HostLine(const TArray<FString>& Addresses, int32 Port);
};

/** The line under the start screen's buttons. It outlives the map changes a failed join causes. */
struct FJoinStatus
{
	FString Text;

	void Joining(const FString& Address);

	/** An address that cannot be tried. */
	void Refused();

	/** The first failure of an attempt stays: the engine reports some of them twice. */
	void Failed(const FString& Message);

	void Clear();

private:
	bool bFailed = false;
};
