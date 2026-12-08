#pragma once

#include "BurgutAgent.h"
#include "BurgutAgentRoles.generated.h"

UCLASS(Blueprintable)
class BURGUTAI_API ABurgutHeroBase : public ABurgutAgent
{
	GENERATED_BODY()

public:
	ABurgutHeroBase();
};

UCLASS(Blueprintable)
class BURGUTAI_API ABurgutHammer : public ABurgutHeroBase
{
	GENERATED_BODY()
};

UCLASS(Blueprintable)
class BURGUTAI_API ABurgutAllyBase : public ABurgutAgent
{
	GENERATED_BODY()

public:
	ABurgutAllyBase();
};

UCLASS(Blueprintable)
class BURGUTAI_API ABurgutAgentEnemyBase : public ABurgutAgent
{
	GENERATED_BODY()

public:
	ABurgutAgentEnemyBase();
};
