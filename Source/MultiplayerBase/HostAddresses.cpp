#include "HostAddresses.h"

#include "Windows/AllowWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_START
#include <winsock2.h>
#include <iphlpapi.h>
THIRD_PARTY_INCLUDES_END
#include "Windows/HideWindowsPlatformTypes.h"

TArray<FString> GetHostAddresses()
{
	const ULONG Flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER | GAA_FLAG_SKIP_FRIENDLY_NAME;
	TArray<FString> Addresses;

	// The list can grow between asking for its size and reading it, so try a few times.
	TArray<uint8> Buffer;
	ULONG Size = 16 * 1024;
	ULONG Result = ERROR_BUFFER_OVERFLOW;
	for (int32 Attempt = 0; Attempt < 3 && Result == ERROR_BUFFER_OVERFLOW; ++Attempt)
	{
		Buffer.SetNumUninitialized(Size);
		Result = GetAdaptersAddresses(AF_INET, Flags, nullptr, reinterpret_cast<IP_ADAPTER_ADDRESSES*>(Buffer.GetData()), &Size);
	}
	if (Result != ERROR_SUCCESS)
	{
		return Addresses;
	}

	for (const IP_ADAPTER_ADDRESSES* Adapter = reinterpret_cast<const IP_ADAPTER_ADDRESSES*>(Buffer.GetData()); Adapter; Adapter = Adapter->Next)
	{
		if (Adapter->OperStatus != IfOperStatusUp)
		{
			continue;
		}
		for (const IP_ADAPTER_UNICAST_ADDRESS* Unicast = Adapter->FirstUnicastAddress; Unicast; Unicast = Unicast->Next)
		{
			const sockaddr_in* Address = reinterpret_cast<const sockaddr_in*>(Unicast->Address.lpSockaddr);
			const auto& Part = Address->sin_addr.S_un.S_un_b;
			Addresses.Add(FString::Printf(TEXT("%d.%d.%d.%d"), Part.s_b1, Part.s_b2, Part.s_b3, Part.s_b4));
		}
	}
	return Addresses;
}
