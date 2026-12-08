#include "BurgutAgentRoles.h"

#include "BurgutAgentMind.h"

ABurgutHeroBase::ABurgutHeroBase()
{
	Team = EBurgutTeam::Heroes;
}

ABurgutAllyBase::ABurgutAllyBase()
{
	Team = EBurgutTeam::Heroes;
	Mind->Policy = EBurgutAgentPolicy::FollowLeader;
}

ABurgutAgentEnemyBase::ABurgutAgentEnemyBase()
{
	Team = EBurgutTeam::Enemies;
	Mind->Policy = EBurgutAgentPolicy::InvestigateThreat;
}
