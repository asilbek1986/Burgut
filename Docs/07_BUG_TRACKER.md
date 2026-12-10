# BUG TRACKER
BUG-001 HIGH [FIXED 2026-12-11, Claude]: AgentMind endi har qanday dushman pawnni ko'radi (IBurgutTeamMember + o'yinchi qahramoni = Heroes). Sinov: -BurgutShot -BurgutAgentTest.
BUG-002 MEDIUM: autonomy default false; verify role configuration.
BUG-003 HIGH [FIXED 2026-12-11, Claude]: BurgutAI.Build.cs ga ModuleDirectory/Agent qo'shildi; o'yin moduli BurgutAgentRoles.h ni ulaydi va yig'iladi.
BUG-004 MEDIUM: repeated actor scans in Guard/Greybox; profile B-070.
BUG-005 MEDIUM: Greybox timer lambdas capture this; lifetime test.
RISK-001 HIGH: dirty Git and untracked Plugins; backup B-004. All open, runtime unverified.
BUG-007 MEDIUM: HealthComponent finite inputs and delegate reentrancy; test.
BUG-008 MEDIUM: Perception profile and delta validation; test.
BUG-009 HIGH [FIXED 2026-12-11, Claude]: TeamSubsystem endi IBurgutTeamMember a'zolarini saqlaydi: ABurgutEnemyBase, ABurgutAgent va ABurgutGuard; ratsiya faqat o'z jamoasiga.
BUG-010 LOW: zero-vector location sentinel and negative alert radius; boundary tests.
