#include "Rules/JoinRules.h"

namespace
{
	bool IsDigits(const FString& Text, int32 MaxLength)
	{
		if (Text.IsEmpty() || Text.Len() > MaxLength)
		{
			return false;
		}
		for (const TCHAR Char : Text)
		{
			if (!FChar::IsDigit(Char))
			{
				return false;
			}
		}
		return true;
	}

	bool IsHost(const FString& Host, bool& bOutIsName)
	{
		TArray<FString> Labels;
		Host.ParseIntoArray(Labels, TEXT("."), false);
		if (Labels.IsEmpty() || Host.Len() > 253)
		{
			return false;
		}

		bool bAllNumbers = true;
		for (const FString& Label : Labels)
		{
			if (Label.IsEmpty() || Label.Len() > 63 || Label.StartsWith(TEXT("-")) || Label.EndsWith(TEXT("-")))
			{
				return false;
			}
			for (const TCHAR Char : Label)
			{
				if (!(Char < 128 && (FChar::IsAlnum(Char) || Char == TEXT('-'))))
				{
					return false;
				}
			}
			bAllNumbers &= IsDigits(Label, Label.Len());
		}

		bOutIsName = !bAllNumbers;
		if (bOutIsName)
		{
			return true;
		}
		// Only numbers: it has to be a whole IPv4 address.
		if (Labels.Num() != 4)
		{
			return false;
		}
		for (const FString& Label : Labels)
		{
			if (!IsDigits(Label, 3) || FCString::Atoi(*Label) > 255)
			{
				return false;
			}
		}
		return true;
	}
} // namespace

bool FJoinRules::ParseAddress(const FString& Typed, FJoinAddress& OutAddress)
{
	FString Host = Typed.TrimStartAndEnd();
	int32 Port = DefaultPort;

	FString Left;
	FString Right;
	if (Host.Split(TEXT(":"), &Left, &Right))
	{
		// A second colon fails the digit check.
		if (!IsDigits(Right, 5))
		{
			return false;
		}
		Host = Left;
		Port = FCString::Atoi(*Right);
	}

	if (Host.Equals(TEXT("localhost"), ESearchCase::IgnoreCase))
	{
		Host = TEXT("127.0.0.1");
	}
	bool bIsName = false;
	if (Port < 1 || Port > 65535 || !IsHost(Host, bIsName))
	{
		return false;
	}
	OutAddress = {Host, Port, bIsName};
	return true;
}

FString FJoinRules::FailureMessage(
	ENetworkFailure::Type Type, const FString& Error, bool bJoining, const FString& Address)
{
	if (Type == ENetworkFailure::OutdatedClient || Type == ENetworkFailure::OutdatedServer)
	{
		return TEXT("The host runs a different version of the game.");
	}
	// What AGameSession::ApproveLogin answers when every place is taken.
	if (Error == TEXT("Server full."))
	{
		return TEXT("The session is full.");
	}
	if (bJoining)
	{
		// A wrong address and a host that is not running look the same: nothing answers.
		return FString::Printf(
			TEXT("No answer from %s. Check the address and that the host is running."), *Address);
	}
	return TEXT("The session ended: lost the connection to the host.");
}

FString FJoinRules::HostLine(const TArray<FString>& Addresses, int32 Port)
{
	TArray<FString> WithPort;
	for (const FString& Address : Addresses)
	{
		// This machine itself, and what an adapter gives itself when it finds no network.
		if (!Address.StartsWith(TEXT("127.")) && !Address.StartsWith(TEXT("169.254.")))
		{
			WithPort.AddUnique(FString::Printf(TEXT("%s:%d"), *Address, Port));
		}
	}
	if (WithPort.IsEmpty())
	{
		return FString::Printf(TEXT("No network address found. Port: %d"), Port);
	}
	return TEXT("Others join at: ") + FString::Join(WithPort, TEXT(" or "));
}

void FJoinStatus::LookingFor(const FString& Name)
{
	Text = FString::Printf(TEXT("Looking for %s..."), *Name);
	bFailed = false;
}

void FJoinStatus::NotFound(const FString& Name)
{
	Failed(FString::Printf(
		TEXT("Could not find a computer called %s. Try the host's IP address, such as 192.168.1.20."), *Name));
}

void FJoinStatus::Joining(const FString& Address)
{
	Text = FString::Printf(TEXT("Joining %s..."), *Address);
	bFailed = false;
}

void FJoinStatus::Refused()
{
	Text = TEXT("That is not an address. Type something like 192.168.1.20 or 192.168.1.20:7777.");
	bFailed = false;
}

void FJoinStatus::Failed(const FString& Message)
{
	if (!bFailed)
	{
		Text = Message;
		bFailed = true;
	}
}

void FJoinStatus::Clear()
{
	Text.Empty();
	bFailed = false;
}
