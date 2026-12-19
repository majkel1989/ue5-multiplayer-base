#include "GameFramework/GameSession.h"
#include "GameMapsSettings.h"
#include "Misc/AutomationTest.h"
#include "Rules/MatchSettings.h"
#include "Misc/ConfigCacheIni.h"
#include "Rules/JoinRules.h"

#if WITH_DEV_AUTOMATION_TESTS

// FR-2.a, FR-2.b: what may be typed as an address.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJoinAddressTest, "MultiplayerBase.Join.Address",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJoinAddressTest::RunTest(const FString& Parameters)
{
	struct FGood
	{
		const TCHAR* Typed;
		const TCHAR* Host;
		int32 Port;
		bool bIsName;
	};
	const FGood Good[] = {{TEXT("192.168.1.20"), TEXT("192.168.1.20"), 7777, false},
		{TEXT("  10.0.0.5:7778 "), TEXT("10.0.0.5"), 7778, false},
		{TEXT("localhost"), TEXT("127.0.0.1"), 7777, false}, {TEXT("LocalHost:8000"), TEXT("127.0.0.1"), 8000, false},
		// Names are looked up before joining.
		{TEXT("my-pc.local"), TEXT("my-pc.local"), 7777, true}, {TEXT("bob-pc"), TEXT("bob-pc"), 7777, true},
		{TEXT("bob-pc:7778"), TEXT("bob-pc"), 7778, true}};
	for (const FGood& Case : Good)
	{
		FJoinAddress Address;
		TestTrue(Case.Typed, FJoinRules::ParseAddress(Case.Typed, Address));
		TestEqual(Case.Typed, Address.Host, FString(Case.Host));
		TestEqual(Case.Typed, Address.Port, Case.Port);
		TestEqual(Case.Typed, Address.bIsName, Case.bIsName);
	}

	const TCHAR* Bad[] = {TEXT(""), TEXT("   "), TEXT("300.1.1.1"), TEXT("1.2.3"), TEXT("1.2.3.4.5"),
		TEXT("1.2.3.4:"), TEXT("1.2.3.4:0"), TEXT("1.2.3.4:70000"), TEXT("1.2.3.4:abc"), TEXT("1.2.3.4:7777:1"),
		TEXT("1.2.3.4?listen"), TEXT("1.2.3.4/Game/Maps/Arena"), TEXT("/Game/Maps/Arena"), TEXT("two words.net"),
		TEXT("12345"), TEXT("a..b"), TEXT("-a.b"), TEXT("bob-pc:0"), TEXT("bob-pc?SpectatorOnly=1"), TEXT("//bob-pc")};
	for (const TCHAR* Typed : Bad)
	{
		FJoinAddress Address;
		TestFalse(FString::Printf(TEXT("refuses '%s'"), Typed), FJoinRules::ParseAddress(Typed, Address));
	}
	return true;
}

// FR-2.b: each way a join fails says which it was.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJoinMessageTest, "MultiplayerBase.Join.Messages",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJoinMessageTest::RunTest(const FString& Parameters)
{
	const FString Address = TEXT("10.0.0.5:7777");
	const auto Message = [&Address](ENetworkFailure::Type Type, const TCHAR* Error, bool bJoining)
	{
		return FJoinRules::FailureMessage(Type, Error, bJoining, Address);
	};

	// "Server full." is the engine's own refusal.
	TestEqual(TEXT("full"), Message(ENetworkFailure::PendingConnectionFailure, TEXT("Server full."), true),
		FString(TEXT("The session is full.")));
	TestEqual(TEXT("older"), Message(ENetworkFailure::OutdatedClient, TEXT("any"), true),
		FString(TEXT("The host runs a different version of the game.")));
	TestEqual(TEXT("newer"), Message(ENetworkFailure::OutdatedServer, TEXT("any"), true),
		FString(TEXT("The host runs a different version of the game.")));
	const FString NoAnswer = TEXT("No answer from 10.0.0.5:7777. Check the address and that the host is running.");
	TestEqual(TEXT("timeout"), Message(ENetworkFailure::ConnectionTimeout, TEXT("any"), true), NoAnswer);
	TestEqual(TEXT("unreachable"), Message(ENetworkFailure::PendingConnectionFailure, TEXT("any"), true), NoAnswer);
	TestEqual(TEXT("after joining"), Message(ENetworkFailure::ConnectionLost, TEXT("any"), false),
		FString(TEXT("The session ended: lost the connection to the host.")));

	FJoinStatus Status;
	Status.Joining(Address);
	TestEqual(TEXT("joining"), Status.Text, FString(TEXT("Joining 10.0.0.5:7777...")));
	Status.Failed(TEXT("first"));
	Status.Failed(TEXT("second"));
	TestEqual(TEXT("first failure stays"), Status.Text, FString(TEXT("first")));
	Status.Joining(Address);
	Status.Failed(TEXT("second"));
	TestEqual(TEXT("a new attempt can fail anew"), Status.Text, FString(TEXT("second")));
	Status.Refused();
	TestEqual(TEXT("bad address"), Status.Text,
		FString(TEXT("That is not an address. Type something like 192.168.1.20 or 192.168.1.20:7777.")));
	Status.LookingFor(TEXT("bob-pc"));
	TestEqual(TEXT("looking up a name"), Status.Text, FString(TEXT("Looking for bob-pc...")));
	Status.NotFound(TEXT("bob-pc"));
	TestEqual(TEXT("unknown name"), Status.Text,
		FString(TEXT("Could not find a computer called bob-pc. Try the host's IP address, such as 192.168.1.20.")));
	Status.Clear();
	TestTrue(TEXT("cleared"), Status.Text.IsEmpty());

	// FR-1.b
	TestEqual(TEXT("host line"), FJoinRules::HostLine({TEXT("192.168.1.20"), TEXT("10.8.0.2")}, 7777),
		FString(TEXT("Others join at: 192.168.1.20:7777 or 10.8.0.2:7777")));
	TestEqual(TEXT("a VPN address counts, one that no other machine can reach does not"),
		FJoinRules::HostLine({TEXT("127.0.0.1"), TEXT("192.168.1.20"), TEXT("169.254.3.4"), TEXT("100.64.0.7"),
			TEXT("192.168.1.20")}, 7778),
		FString(TEXT("Others join at: 192.168.1.20:7778 or 100.64.0.7:7778")));
	TestEqual(TEXT("only unreachable addresses"), FJoinRules::HostLine({TEXT("127.0.0.1")}, 7777),
		FString(TEXT("No network address found. Port: 7777")));
	TestEqual(TEXT("no network"), FJoinRules::HostLine({}, 7777),
		FString(TEXT("No network address found. Port: 7777")));
	return true;
}

// FR-1.a, FR-2.b: the game opens on the start screen, and a fifth player is turned away.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJoinSettingsTest, "MultiplayerBase.Join.ProjectSettings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJoinSettingsTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("opens on the empty map"), UGameMapsSettings::GetGameDefaultMap(),
		FString(TEXT("/Engine/Maps/Entry")));
	TestEqual(TEXT("with the start screen's rules"), UGameMapsSettings::GetGameModeForMapName(TEXT("Entry")),
		FString(TEXT("/Script/MultiplayerBase.MultiplayerBaseMenuGameMode")));
	// FR-3, FR-10.a: the shipped settings are complete and usable, and let four in.
	TArray<FString> Problems;
	const FMatchSettings Match = FMatchSettings::Read(
		[](const TCHAR* Name, FString& OutValue)
		{ return GConfig->GetString(TEXT("MultiplayerBase.Match"), Name, OutValue, GGameIni); },
		Problems);
	TestEqual(TEXT("no problems in the file"), Problems.Num(), 0);
	TestEqual(TEXT("four players"), Match.PlayerLimit, 4);
	// FR-3.a: a fifth cannot get in by asking to watch.
	TestEqual(TEXT("no spectators"), GetDefault<AGameSession>()->MaxSpectators, 0);
	// FR-9.a, FR-9.c: a game that stops answering is given up on soon.
	float Timeout = 0.0f;
	GConfig->GetFloat(TEXT("/Script/OnlineSubsystemUtils.IpNetDriver"), TEXT("ConnectionTimeout"), Timeout, GEngineIni);
	TestEqual(TEXT("seconds without an answer"), Timeout, 15.0f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
