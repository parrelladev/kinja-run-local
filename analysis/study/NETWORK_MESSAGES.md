# Catálogo de mensagens (gerado de dump.cs por tools/study/msg_table.py)

Colunas: opcode (`ET.OuterOpcode`), nome, tipo (pela interface), par por nome (P), tratador de envio do servidor (`AMHandler<T>`, C), helpers com nome correspondente (P), campos (C, sem RpcId/Error/Message).

| opcode | mensagem | tipo | par | tratador | helper | campos |
|---|---|---|---|---|---|---|
| 10002 | `C2G_Ping` | pedido | G2C_Ping |  |  |  |
| 10003 | `G2C_Ping` | resposta | C2G_Ping |  |  | long Time |
| 10004 | `C2G_Login` | pedido | G2C_Login |  | LoginHelper.Login | string Token; string Version |
| 10005 | `G2C_Login` | resposta | C2G_Login |  |  | string AccountId; long ServerTime; long UnsealTime |
| 10006 | `G2C_Disconnect` | mensagem |  | G2C_DisconnectHandler |  |  |
| 10007 | `C2G_AccountAuth` | pedido | G2C_AccountAuth |  |  | string AccountUid; string Token |
| 10008 | `G2C_AccountAuth` | resposta | C2G_AccountAuth |  |  |  |
| 10009 | `PlayerData` | dado |  |  |  |  |
| 10010 | `PlayerHero` | dado |  |  |  | int HeroId; int Level; int Star; List<int> HeroTalent |
| 10011 | `PlayerItem` | dado |  |  |  | int ItemId; int Count |
| 10012 | `PlayerEquip` | dado |  |  |  | int EquipId; int Uid; int Level; int Quality; int Part; bool IsWear |
| 10013 | `PlayerRegion` | dado |  |  |  | int RegionId; bool IsPass; long MaxScore; int ConsecutiveLostCount; List<bool> DifficultPass |
| 10014 | `PlayerTalentData` | dado |  |  |  | int TalentLevel; int ExtraTalentLevel |
| 10015 | `G2C_HeroInfo` | mensagem |  | G2C_HeroInfoHandler |  | int EquipHeroId; List<PlayerHero> HerosInfo |
| 10016 | `G2C_ItemInfo` | mensagem |  | G2C_ItemInfoHandler |  | List<PlayerItem> ItemsInfo |
| 10017 | `G2C_ItemInfoUpdate` | mensagem |  | G2C_ItemInfoUpdateHandler |  | List<PlayerItem> ItemsInfo |
| 10018 | `G2C_TalentData` | mensagem |  | G2C_TalentDataHandler |  | int TalentLevel; int ExtraTalentLevel |
| 10019 | `G2C_EquipData` | mensagem |  | G2C_EquipDataHandler |  | List<PlayerEquip> EquipsInfo |
| 10020 | `G2C_EquipDataUpdate` | mensagem |  | G2C_EquipDataUpdateHandler |  | List<PlayerEquip> EquipsInfo |
| 10021 | `G2C_RegionData` | mensagem |  | G2C_RegionDataHandler |  | int SelectRegion; int MaxRegion; int MaxRegionProgress; List<PlayerRegion> RegionsInfo; List<ToClientProductItem> SupportGifts |
| 10022 | `G2C_RegionUpdate` | mensagem |  | G2C_RegionUpdateHandler |  | int SelectRegion; int MaxRegion; int MaxRegionProgress; PlayerRegion RegionsInfo; List<ToClientProductItem> SupportGifts |
| 10023 | `G2C_PlayerData` | mensagem |  | G2C_PlayerDataHandler |  | string PlayerName; long RegTime; long LastTime; string Lang; int Level; long Coin; long Diamond; long Power; long Exp; bool IsNewDay; int CumulativeLoginDays; List<string> PlayerStatus; List<long> PlayerStatusTime; int RenameCount; int Icon; int IconFrame; long Union; long UnionHelpLastTime |
| 10024 | `G2C_PlayerDataUpdate` | mensagem |  | G2C_PlayerDataUpdateHandler |  | string PlayerName; int Level; long Coin; long Diamond; long Power; long Exp; List<string> PlayerStatus; List<long> PlayerStatusTime; int RenameCount; int Icon; int IconFrame; long Union; long UnionHelpLastTime |
| 10025 | `C2G_EnterGame` | pedido | G2C_EnterGame |  |  | int EnemyCount; int RegionId |
| 10026 | `G2C_EnterGame` | resposta | C2G_EnterGame |  |  | int CalcBaseAtkWithoutBuff; int CalcEquipAtkWithoutBuff; int CalcEquipBaseAtkWithoutBuff; List<RegionMonsterInfo> regionMonsterInfos |
| 10027 | `C2G_KillEnemy` | pedido | G2C_KillEnemy |  | FightHelper.KillEnemy | int EnemyId; bool IsBoss; int InstanceId |
| 10028 | `G2C_KillEnemy` | resposta | C2G_KillEnemy |  |  | int Gold; int Diamond; int Exp; List<ItemInfo> Items; List<int> EquipsUid; int CalcBaseAtkWithoutBuff; int CalcEquipAtkWithoutBuff; int CalcEquipBaseAtkWithoutBuff |
| 10029 | `C2G_EndGame` | pedido | G2C_EndGame |  | FightHelper.EndGame | long Score; int Stage; int BudCount; int PerfectSkillCount; int SkillCount |
| 10030 | `G2C_EndGame` | resposta | C2G_EndGame |  |  | int RegionId; bool IsNewStage; bool IsNewScore; bool IsNewChapter; bool IsPass; bool IsReplay; int LostCount; int Gold; int Diamond; int Exp; List<ItemInfo> Items; List<int> EquipsUid; int PiggyDiamond; int BpExp |
| 10031 | `ItemInfo` | dado |  |  |  | int ItemId; int ItemCount |
| 10032 | `EquipInfo` | dado |  |  |  | int EquipId; int EquipLevel; int EquipQuality |
| 10033 | `HeroInfo` | dado |  |  |  | int HeroId; int HeroQuality |
| 10034 | `C2G_TalentUpgrade` | pedido | G2C_TalentUpgrade |  |  | int TalentId |
| 10035 | `G2C_TalentUpgrade` | resposta | C2G_TalentUpgrade |  |  | int TalentLevel; int ExtraTalentLevel |
| 10036 | `ShopChestInfo` | dado |  |  |  | int ChestId; int DayRemainNum; long NextTime; int TotalOpenTimes; List<string> GroupIds; List<int> GroupNums |
| 10037 | `G2C_ShopChestState` | mensagem |  | G2C_ShopChestStateHandler |  | List<ShopChestInfo> List; long LastRefreshTime |
| 10038 | `C2G_BuyChest` | pedido | G2C_BuyChest |  | ShopHelper.BuyChest | bool Ad; int ChestId |
| 10039 | `G2C_BuyChest` | resposta | C2G_BuyChest |  |  |  |
| 10040 | `G2C_BuyChestMsg` | mensagem |  | G2C_BuyChestHandler |  | int Way; int ChestId; List<int> ContentIds; int Cost; List<ItemInfo> ExtraReward; List<ServerPackItem> ServerPackItem |
| 10041 | `C2G_PlayerVariable` | mensagem | G2C_PlayerVariable |  |  | List<int> GuideIds |
| 10042 | `G2C_PlayerVariable` | mensagem | C2G_PlayerVariable | G2C_PlayerVariableHandler |  | List<int> GuideIds |
| 10043 | `C2G_WearEquip` | pedido | G2C_WearEquip |  | EquipHelper.WearEquip | short Part; int EquipUid |
| 10044 | `G2C_WearEquip` | resposta | C2G_WearEquip |  |  | short Part; int EquipUid |
| 10045 | `PlayerTask` | dado |  |  |  | int TaskId; int TaskProgress; int TaskState; int TaskType; bool IsDailyTask |
| 10046 | `C2G_UpgradeEquip` | pedido | G2C_UpgradeEquip |  | EquipHelper.UpgradeEquip | int EquipUid |
| 10047 | `G2C_UpgradeEquip` | resposta | C2G_UpgradeEquip |  |  |  |
| 10048 | `C2G_CompoundEquip` | pedido | G2C_CompoundEquip |  | EquipHelper.CompoundEquip | int EquipUid; int EquipUidCost1; int EquipUidCost2 |
| 10049 | `G2C_CompoundEquip` | resposta | C2G_CompoundEquip |  |  | int EquipUid; List<EquipInfo> CostEquips |
| 10050 | `C2G_OneKeyCompoundEquip` | pedido | G2C_OneKeyCompoundEquip |  | EquipHelper.OneKeyCompoundEquip |  |
| 10051 | `G2C_OneKeyCompoundEquip` | resposta | C2G_OneKeyCompoundEquip |  |  | List<int> EquipUids; List<EquipInfo> CostEquips |
| 10052 | `G2C_DeleteEquip` | mensagem |  | G2C_DeleteEquipHandler |  | List<int> EquipUids |
| 10053 | `C2G_BreakEquip` | pedido | G2C_BreakEquip |  | EquipHelper.BreakEquip | int EquipUid |
| 10054 | `G2C_BreakEquip` | resposta | C2G_BreakEquip |  |  | EquipInfo BreakEquip; List<int> RetItemIds; List<int> RetItemNums |
| 10055 | `ShopItemData` | dado |  |  |  | int Id; int Progress |
| 10056 | `G2C_RandomShopData` | mensagem |  | G2C_RandomShopDataHandler |  | List<ShopItemData> Goods; long LastRefreshTime |
| 10057 | `C2G_BuyRandomShop` | pedido | G2C_BuyRandomShop |  | ShopHelper.BuyRandomShop | int Index |
| 10058 | `G2C_BuyRandomShop` | resposta | C2G_BuyRandomShop |  |  | int Index |
| 10059 | `TaskData` | dado |  |  |  | int TaskId; int TaskProgress; int TaskState; int TaskType |
| 10060 | `G2C_TaskData` | mensagem |  | G2C_TaskDataHandler |  | List<TaskData> DailyTasks; List<TaskData> AchievementTasks; long LastRefreshTime |
| 10061 | `G2C_DailyTaskUpdate` | mensagem |  | G2C_DailyTaskUpdateHandler |  | List<TaskData> DailyTasks; long LastRefreshTime |
| 10062 | `G2C_TaskProgressUpdate` | mensagem |  | G2C_TaskProgressUpdateHandler |  | int TaskId; int TaskProgress; int TaskState; bool IsDaily |
| 10063 | `C2G_RewardTask` | pedido | G2C_RewardTask |  | TaskHelper.RewardTask | int TaskId; bool IsDaily |
| 10064 | `G2C_RewardTask` | resposta | C2G_RewardTask |  |  | TaskData TaskData |
| 10065 | `G2C_SignInData` | mensagem |  | G2C_SignInDataHandler |  | int MaxSignInDay; int CurrentSignInDay; long LastSignInTime; int SumSignInDay; int NewSignInDay; int SumSignInRewardCount |
| 10066 | `C2G_SignIn` | pedido | G2C_SignIn |  | SignInHelper.SignIn | int Day |
| 10067 | `G2C_SignIn` | resposta | C2G_SignIn |  |  | int Day |
| 10068 | `G2C_FunctionData` | mensagem |  | G2C_FunctionDataHandler |  | List<int> UnlockFuncs |
| 10069 | `G2C_FunctionUpdate` | mensagem |  | G2C_FunctionUpdateHandler |  | List<int> UnlockFuncs |
| 10070 | `RegionRewardRecord` | dado |  |  |  | int RegionId; int RewardRecordValue |
| 10071 | `G2C_RegionRewardRecord` | mensagem |  | G2C_RegionRewardRecordHandler |  | List<RegionRewardRecord> Records |
| 10072 | `C2G_GainRegionReward` | pedido | G2C_GainRegionReward |  | RegionHelper.GainRegionReward | int RegionId; int Record |
| 10073 | `G2C_GainRegionReward` | resposta | C2G_GainRegionReward |  |  | int RegionId; int Record |
| 10074 | `ServerPackItem` | dado |  |  |  | int Id; int Value; int Type |
| 10075 | `G2C_GetRewardNotifies` | mensagem |  | G2C_GetRewardNotifiesHandler |  | int Type; int IntParameter; List<ServerPackItem> Rewards; string StrParameterType; string StrParameter |
| 10076 | `C2G_NextRecoverPowerTime` | mensagem | G2C_NextRecoverPowerTime |  |  |  |
| 10077 | `G2C_NextRecoverPowerTime` | mensagem | C2G_NextRecoverPowerTime | G2C_NextRecoverPowerTimeHandler |  | long NextRecoverTime |
| 10078 | `C2G_HangUpData` | pedido | G2C_HangUpData |  | HangUpHelper.GetHangUpData |  |
| 10079 | `G2C_HangUpData` | resposta | C2G_HangUpData |  |  | long StartTime; long LastUpdateTime; long NextUpdateTime; int AdCount; int DiamondCount; List<ItemInfo> Items; long LastRefreshTime; int PowerCount; List<EquipInfo> equips |
| 10080 | `G2C_CheckPushGiftBag` | mensagem |  | G2C_CheckPushGiftBagHandler |  |  |
| 10081 | `C2G_BuyCoin` | pedido | G2C_BuyCoin |  | ShopHelper.BuyCoin | short BuyType; int CoinNum |
| 10082 | `G2C_BuyCoin` | resposta | C2G_BuyCoin |  |  | short BuyType; int GainCoin; int CostDiamond |
| 10083 | `C2G_RewardHangUp` | pedido | G2C_RewardHangUp |  | HangUpHelper.RewardHangUp | short RewardType |
| 10084 | `G2C_RewardHangUp` | resposta | C2G_RewardHangUp |  |  | short RewardType; long StartTime; long LastUpdateTime; long NextUpdateTime; int AdCount; int DiamondCount; List<ItemInfo> Items; List<ItemInfo> RewardItems; int CostDiamond; int PowerCount; int CostPower; List<int> RewardEquipsUid; List<ItemInfo> ExtraItems |
| 10085 | `C2G_GMRequest` | pedido | G2C_GMRequest |  |  | List<int> ItemIds; List<int> ItemNums; List<int> EquipIds; List<int> EquipLevels; List<int> EquipQualitys; int Region |
| 10086 | `G2C_GMRequest` | resposta | C2G_GMRequest |  |  |  |
| 10087 | `C2G_Resurgence` | pedido | G2C_Resurgence |  | FightHelper.Resurgence | bool Ad |
| 10088 | `G2C_Resurgence` | resposta | C2G_Resurgence |  |  | int Type; int Cost; float ResurgenceHp |
| 10089 | `PlayerIAPNumRecord` | dado |  |  |  | int IapId; int BuyNum; long LastBuyTime |
| 10090 | `G2C_VerifyPurchase` | mensagem |  |  |  | int State; int IapId; string ProductId; string TransactionId |
| 10091 | `G2C_PurchaseHistory` | mensagem |  | G2C_PurchaseHistoryHandler |  | List<PlayerIAPNumRecord> Histroy |
| 10092 | `G2C_DayNum` | mensagem |  | G2C_DayNumHandler |  | int AdFillPowerCount; int FillPowerCount; int AdBuyCoinCount; int AdCount |
| 10093 | `C2G_FillPower` | pedido | G2C_FillPower |  | ShopHelper.FillPower | bool Ad |
| 10094 | `G2C_FillPower` | resposta | C2G_FillPower |  |  | int FillPower; int Cost |
| 10095 | `G2C_RegionRewardRecordUpdate` | mensagem |  | G2C_RegionRewardRecordUpdateHandler |  | RegionRewardRecord Record |
| 10096 | `C2G_ChangeUserLanguage` | mensagem |  |  |  | string Language |
| 10097 | `C2G_ChangeSelectRegion` | mensagem |  |  |  | int RegionId |
| 10098 | `C2G_EnterActivity` | pedido | G2C_EnterActivity |  | FightHelper.EnterActivity | int ActivityId; int EnemyCount |
| 10099 | `G2C_EnterActivity` | resposta | C2G_EnterActivity |  |  | int Level |
| 10100 | `C2G_KillActivityEnemy` | pedido | G2C_KillActivityEnemy |  | FightHelper.KillActivityEnemy | int EnemyId; bool IsBoss; int InstanceId; bool IsWingman |
| 10101 | `G2C_KillActivityEnemy` | resposta | C2G_KillActivityEnemy |  |  | int Gold; int Diamond; int Exp; List<ItemInfo> Items; List<int> EquipsUid; int InstanceId |
| 10102 | `C2G_EndActivity` | pedido | G2C_EndActivity |  | FightHelper.EndActivity | long Score; int Stage; int BudCount |
| 10103 | `G2C_EndActivity` | resposta | C2G_EndActivity |  |  | int ActivityId; int Gold; int Diamond; int Exp; List<ItemInfo> Items; List<int> EquipsUid; int ChallengeTimes; int ActivityLevel |
| 10104 | `G2C_UpdateActivityData` | mensagem |  | G2C_UpdateActivityDataHandler |  | int ActivityType |
| 10105 | `FightActivityInfo` | dado |  |  |  | int ActivityId; int ChallengeTimes; int Level; short SelectHard; List<int> Buffs; List<int> ChestStatus; int Stage; int RegionId |
| 10106 | `G2C_FightActivityInfo` | mensagem |  | G2C_FightActivityInfoHandler |  | List<FightActivityInfo> Info; long LastRefreshTime |
| 10107 | `C2G_ActivityExtraTime` | pedido | G2C_ActivityExtraTime |  | FightHelper.ActivityExtraTime |  |
| 10108 | `G2C_ActivityExtraTime` | resposta | C2G_ActivityExtraTime |  |  |  |
| 10109 | `C2G_RefreshData` | mensagem |  |  | AccountHelper.RefreshData | int Module |
| 10110 | `G2C_HangUpRefresh` | mensagem |  | G2C_HangUpRefreshHandler |  | int AdCount; int DiamondCount; long LastRefreshTime; int PowerCount |
| 10111 | `C2G_GainActivityReward` | pedido | G2C_GainActivityReward |  |  | int ActivityId; int Index |
| 10112 | `G2C_GainActivityReward` | resposta | C2G_GainActivityReward |  |  |  |
| 10113 | `C2G_SelectActivityHard` | pedido | G2C_SelectActivityHard |  |  | int ActivityId; int Index |
| 10114 | `G2C_SelectActivityHard` | resposta | C2G_SelectActivityHard |  |  |  |
| 10115 | `C2G_GetActivityExtraReward` | pedido | G2C_GetActivityExtraReward |  | ActivityHelper.GetActivityExtraReward |  |
| 10116 | `G2C_GetActivityExtraReward` | resposta | C2G_GetActivityExtraReward |  |  |  |
| 10117 | `C2G_UpdateActivityEnemyCount` | pedido | G2C_UpdateActivityEnemyCount |  |  | int EnemyCount |
| 10118 | `G2C_UpdateActivityEnemyCount` | resposta | C2G_UpdateActivityEnemyCount |  |  |  |
| 10119 | `C2G_ChinaLogin` | pedido | G2C_ChinaLogin |  |  | string UserName; string PassWord; string IdCard |
| 10120 | `G2C_ChinaLogin` | resposta | C2G_ChinaLogin |  |  | string AccountId; long ServerTime; long Age |
| 10121 | `C2G_ChinaRegister` | pedido | G2C_ChinaRegister |  |  | string UserName; string PassWord |
| 10122 | `G2C_ChinaRegister` | resposta | C2G_ChinaRegister |  |  |  |
| 10123 | `PlayerHeroData` | dado |  |  |  | int EquipHero |
| 10124 | `C2G_Rename` | pedido | G2C_Rename |  |  | string Name |
| 10125 | `G2C_Rename` | resposta | C2G_Rename |  |  |  |
| 10126 | `BadgeInfo` | dado |  |  |  | string BadgeId; bool IsReward |
| 10127 | `PlayerBadge` | dado |  |  |  |  |
| 10128 | `BadgePlayerData` | dado |  |  |  | string BadgeId; int Progress; int Level; int State |
| 10129 | `G2C_BadgePlayerData` | mensagem |  | G2C_BadgeHandler |  | List<BadgePlayerData> Data |
| 10130 | `C2G_RewardBadge` | pedido | G2C_RewardBadge |  |  | string BadgeId |
| 10131 | `G2C_RewardBadge` | resposta | C2G_RewardBadge |  |  | List<BadgePlayerData> Data |
| 10132 | `RankingData` | dado |  |  |  | int Rank; int RankDiff; long PlayerId; int Level; string PlayerName; string Icon; string Badge; long Score; int IconFrame |
| 10133 | `C2G_RankingData` | pedido | G2C_RankingData |  |  | int RegionId; int Day; int MinRank; int MaxRank |
| 10134 | `G2C_RankingData` | resposta | C2G_RankingData |  |  | List<RankingData> Ranks; long PlayerCount |
| 10135 | `C2G_PersonData` | pedido | G2C_PersonData |  |  | long PlayerId |
| 10136 | `G2C_PersonData` | resposta | C2G_PersonData |  |  | string Name; int Level; string Icon; List<string> BadgeId; List<PlayerEquip> EquipsInfo; int IconFrame; int EquipHeroId |
| 10137 | `C2G_EquipHero` | pedido | G2C_EquipHero |  | HeroHelper.EquipHero | int EquipHeroId |
| 10138 | `G2C_EquipHero` | resposta | C2G_EquipHero |  |  | int EquipHeroId |
| 10139 | `C2G_HeroLevelUp` | pedido | G2C_HeroLevelUp |  | HeroHelper.HeroLevelUp | int HeroId; bool IsLevelUpMax |
| 10140 | `G2C_HeroLevelUp` | resposta | C2G_HeroLevelUp |  |  | int HeroId; int LevelUp |
| 10141 | `C2G_ExchangeHero` | pedido | G2C_ExchangeHero |  | HeroHelper.ExchangeHero | int HeroId; int UseUniversalHeroFragment |
| 10142 | `G2C_ExchangeHero` | resposta | C2G_ExchangeHero |  |  | int HeroId |
| 10143 | `C2G_HeroStarUp` | pedido | G2C_HeroStarUp |  | HeroHelper.HeroStarUp | int HeroId |
| 10144 | `G2C_HeroStarUp` | resposta | C2G_HeroStarUp |  |  | int HeroId |
| 10145 | `C2G_ExchangeUniversalFragment` | pedido | G2C_ExchangeUniversalFragment |  |  | int HeroFragmentId; int ExchangeCount |
| 10146 | `G2C_ExchangeUniversalFragment` | resposta | C2G_ExchangeUniversalFragment |  |  |  |
| 10147 | `DiscardVersion` | dado |  |  |  | string Version |
| 10148 | `C2G_CommonRankingData` | pedido | G2C_CommonRankingData |  |  | int RankId; int Day; int MinRank; int MaxRank; long PlayerId; int Order; int RankType; long Date |
| 10149 | `G2C_CommonRankingData` | resposta | C2G_CommonRankingData |  |  | List<RankingData> Ranks; long PlayerCount |
| 10150 | `C2G_ActivitySkillRefresh` | pedido | G2C_ActivitySkillRefresh |  |  | int Type |
| 10151 | `G2C_ActivitySkillRefresh` | resposta | C2G_ActivitySkillRefresh |  |  |  |
| 10152 | `G2C_BuffCfgMessage` | mensagem |  | G2C_BuffCfgHandler |  | List<BuffInfo> BuffInfos |
| 10153 | `BuffInfo` | dado |  |  |  | int BuffId; int BuffValue |
| 10154 | `RegionMonsterInfo` | dado |  |  |  | int MonsterId; int Atk; long Hp; int SpeAtk; long SpeHp; int RunAtk; long RunHp; int WingmanAtk; long WingmanHp; int BossAtk; long BossHp; int Level |
| 10155 | `C2G_EnterSecret` | pedido | G2C_EnterSecret |  | FightHelper.EnterSecret | int SecretId; int EnemyCount |
| 10156 | `G2C_EnterSecret` | resposta | C2G_EnterSecret |  |  | int BigSecretId |
| 10157 | `C2G_KillSecretEnemy` | pedido | G2C_KillSecretEnemy |  | FightHelper.KillSecretEnemy | int EnemyId; bool IsBoss; int InstanceId |
| 10158 | `G2C_KillSecretEnemy` | resposta | C2G_KillSecretEnemy |  |  | int Gold; int Diamond; int Exp; List<ItemInfo> Items; List<int> EquipsUid; int CalcBaseAtkWithoutBuff; int CalcEquipAtkWithoutBuff |
| 10159 | `C2G_EndSecret` | pedido | G2C_EndSecret |  | FightHelper.EndSecret | int Stage; int DamageCount; long KillBossTime; int DamageCountInBossTime; int RunHarmTimes; int DropCount |
| 10160 | `G2C_EndSecret` | resposta | C2G_EndSecret |  |  | int RegionId; bool IsPass; int Gold; int Diamond; int Exp; List<ItemInfo> Items; List<int> EquipsUid; long CostTime; List<bool> Stars |
| 10161 | `C2G_RewardSecret` | pedido | G2C_RewardSecret |  |  | int SecretId; int ChestNumber |
| 10162 | `G2C_RewardSecret` | resposta | C2G_RewardSecret |  |  |  |
| 10163 | `SecretInfo` | dado |  |  |  | int SecretId; List<SecretChest> SecretChest |
| 10164 | `G2C_SecretData` | mensagem |  | G2C_SecretDataHandler |  | List<SecretInfo> Secrets |
| 10165 | `G2C_SecretUpdate` | mensagem |  | G2C_SecretUpdateHandler |  | SecretInfo Secret |
| 10166 | `C2G_EnterGlobefish` | pedido | G2C_EnterGlobefish |  | FightHelper.EnterGlobeFish | int GlobefishId; int EnemyCount |
| 10167 | `G2C_EnterGlobefish` | resposta | C2G_EnterGlobefish |  |  |  |
| 10168 | `C2G_KillGlobefishEnemy` | pedido | G2C_KillGlobefishEnemy |  | FightHelper.KillGlobeFishEnemy | int EnemyId; int InstanceId |
| 10169 | `G2C_KillGlobefishEnemy` | resposta | C2G_KillGlobefishEnemy |  |  | int Gold; List<ItemInfo> Items; int InstanceId |
| 10170 | `C2G_EndGlobefish` | pedido | G2C_EndGlobefish |  | FightHelper.EndGlobeFish | int Stage |
| 10171 | `G2C_EndGlobefish` | resposta | C2G_EndGlobefish |  |  | int GlobefishId; int Gold; List<ItemInfo> Items; int ChallengeTimes; int GlobefishLevel; int KillEnemyCount |
| 10172 | `FightGlobefishInfo` | dado |  |  |  | int GlobefishId; int ChallengeTimes; int Level; List<int> Buffs; List<int> ChestStatus; int Stage; int RegionId |
| 10173 | `G2C_FightGlobefishInfo` | mensagem |  |  |  | List<FightGlobefishInfo> Info; long LastRefreshTime |
| 10174 | `C2G_EnterBigSecret` | pedido | G2C_EnterBigSecret |  | FightHelper.EnterBigSecret | int EnemyCount |
| 10175 | `G2C_EnterBigSecret` | resposta | C2G_EnterBigSecret |  |  | int BigSecretId; int DailyBuff; int DailyMonsterBuff |
| 10176 | `C2G_KillBigSecretEnemy` | pedido | G2C_KillBigSecretEnemy |  | FightHelper.KillBigSecretEnemy | int EnemyId; bool IsBoss; int InstanceId |
| 10177 | `G2C_KillBigSecretEnemy` | resposta | C2G_KillBigSecretEnemy |  |  | int Gold; int Diamond; int Exp; List<ItemInfo> Items; List<int> EquipsUid; int CalcBaseAtkWithoutBuff; int CalcEquipAtkWithoutBuff |
| 10178 | `C2G_EndBigSecret` | pedido | G2C_EndBigSecret |  | FightHelper.EndBigSecret | int Stage |
| 10179 | `G2C_EndBigSecret` | resposta | C2G_EndBigSecret |  |  | int Gold; int Diamond; int Exp; List<ItemInfo> Items; List<int> EquipsUid; int BigSecretId; long Rank; long Stage |
| 10180 | `C2G_GlobeFishBuff` | pedido | G2C_GlobeFishBuff |  |  | List<int> Buffs |
| 10181 | `G2C_GlobeFishBuff` | resposta | C2G_GlobeFishBuff |  |  |  |
| 10182 | `BigSecretBuffData` | dado |  |  |  | int BigSecretId; int DailyBuff; int DailyMonsterBuff |
| 10183 | `G2C_BigSecretData` | mensagem |  | G2C_BigSecretDataHandler |  | int CurrentBigSecretId; int CurrentBigSecretStage; int CurrentBigSecretRank; List<BigSecretBuffData> BigSecretBuffData |
| 10184 | `C2G_EnterWorldCup` | pedido | G2C_EnterWorldCup |  | FightHelper.EnterWorldCup | int WorldCupId |
| 10185 | `G2C_EnterWorldCup` | resposta | C2G_EnterWorldCup |  |  | long TodayBestScore |
| 10186 | `C2G_EndWorldCup` | pedido | G2C_EndWorldCup |  | FightHelper.EndWorldCup | long totalRoad; long PauseGameTime |
| 10187 | `G2C_EndWorldCup` | resposta | C2G_EndWorldCup |  |  | long CostTime; long totalRoad; long LastCountTime; List<RankingData> RankingDatas; int BpExp |
| 10188 | `C2G_ClearWorldCupCD` | pedido | G2C_ClearWorldCupCD |  |  | int WorldCupId |
| 10189 | `G2C_ClearWorldCupCD` | resposta | C2G_ClearWorldCupCD |  |  |  |
| 10190 | `G2C_PlayerWorldCupUpdate` | mensagem |  |  |  | long NextCountTime; int ActivityCount |
| 10191 | `G2C_PlayerRankRewardData` | mensagem |  | G2C_PlayerRankRewardDataHandler |  | List<PlayerRankRewardData> playerRankRewardDatas |
| 10192 | `PlayerRankRewardData` | dado |  |  |  | long Day; int Gold; int Diamond; int Rank; int RankId; string RankType; List<ItemInfo> ItemInfos; List<EquipInfo> EquipInfos; int PlayerRankId |
| 10193 | `C2G_CommonRankReward` | pedido | G2C_CommonRankReward |  |  | int RankId; int RankType; int Day; long Date; int PlayerRankId |
| 10194 | `G2C_CommonRankReward` | resposta | C2G_CommonRankReward |  |  | PlayerRankRewardData playerRankRewardData |
| 10195 | `C2G_BigSecretTotalRank` | pedido | G2C_BigSecretTotalRank |  |  |  |
| 10196 | `G2C_BigSecretTotalRank` | resposta | C2G_BigSecretTotalRank |  |  | int BigSecretId; List<RankingData> Ranks |
| 10197 | `C2G_RefreshRankReward` | pedido | G2C_RefreshRankReward |  |  |  |
| 10198 | `G2C_RefreshRankReward` | resposta | C2G_RefreshRankReward |  |  | List<PlayerRankRewardData> playerRankRewardDatas |
| 10199 | `C2G_RankTotalPeople` | pedido | G2C_RankTotalPeople |  |  | int RankId; int RankType; long Day |
| 10200 | `G2C_RankTotalPeople` | resposta | C2G_RankTotalPeople |  |  | int RankTotalPeople; int Rank |
| 10201 | `PlayerSecret` | dado |  |  |  | int MaxSecretId |
| 10202 | `SecretChest` | dado |  |  |  | int ChestNumber; bool Receivable; bool Received |
| 10203 | `C2G_PauseGame` | pedido | G2C_PauseGame |  | FightHelper.PauseGame |  |
| 10204 | `G2C_PauseGame` | resposta | C2G_PauseGame |  |  |  |
| 10205 | `C2G_ContinueGame` | pedido | G2C_ContinueGame |  | FightHelper.ContinueGame |  |
| 10206 | `G2C_ContinueGame` | resposta | C2G_ContinueGame |  |  |  |
| 10207 | `PlayerIcon` | dado |  |  |  | int IconId; long ExpireTime; int IconType |
| 10208 | `C2G_PlayerIcon` | pedido | G2C_PlayerIcon |  |  |  |
| 10209 | `G2C_PlayerIcon` | resposta | C2G_PlayerIcon |  |  | List<PlayerIcon> playerIcons; int EquipIconId; int EquipIconFrameId |
| 10210 | `C2G_ChangeIcon` | pedido | G2C_ChangeIcon |  |  | int IconId; int IconType |
| 10211 | `G2C_ChangeIcon` | resposta | C2G_ChangeIcon |  |  |  |
| 10212 | `SpecialShopItemData` | dado |  |  |  | int Id; int CostType; int Price; int Level |
| 10213 | `C2G_SpecialShopData` | pedido | G2C_SpecialShopData |  | ShopHelper.GetSpecialShopData |  |
| 10214 | `G2C_SpecialShopData` | resposta | C2G_SpecialShopData |  |  | List<SpecialShopItemData> Goods |
| 10215 | `C2G_BuySpecialShop` | pedido | G2C_BuySpecialShop |  | ShopHelper.BuySpecialShop | int Index |
| 10216 | `G2C_BuySpecialShop` | resposta | C2G_BuySpecialShop |  |  | int BuyCount; int GoodsId |
| 10217 | `C2G_HeroTalentUpgrade` | pedido | G2C_HeroTalentUpgrade |  |  | int HeroId; int TalentId |
| 10218 | `G2C_HeroTalentUpgrade` | resposta | C2G_HeroTalentUpgrade |  |  | int HeroId; int TalentId |
| 10219 | `G2C_PlayerHeroDataUpdate` | mensagem |  | G2C_PlayerHeroDataUpdateHandler |  | int EquipHeroId; List<PlayerHero> HerosInfo |
| 10220 | `G2C_GetPlayerHero` | mensagem |  | G2C_GetPlayerHeroHandler |  | List<int> HeroIds |
| 10221 | `G2C_PlayerIconDataUpdate` | mensagem |  | G2C_PlayerIconDataUpdateHandler |  | List<PlayerIcon> PlayerIcon |
| 10222 | `G2C_PlayerIconData` | mensagem |  | G2C_PlayerIconDataHandler |  | List<PlayerIcon> playerIcons; int EquipIconId; int EquipIconFrameId |
| 10223 | `C2G_UnloadPlayerIconFrame` | pedido | G2C_UnloadPlayerIconFrame |  |  |  |
| 10224 | `G2C_UnloadPlayerIconFrame` | resposta | C2G_UnloadPlayerIconFrame |  |  |  |
| 10225 | `G2C_PlayerChapterGiftData` | mensagem |  | G2C_PlayerChapterGiftDataHandler |  | List<PlayerChapterData> PlayerChapterDatas; List<PublicGiftData> PublicGiftData |
| 10226 | `G2C_PlayerChapterGiftUpdate` | mensagem |  | G2C_PlayerChapterGiftUpdateHandler |  | List<PlayerChapterData> PlayerChapterDatas; List<PublicGiftData> PublicGiftData |
| 10227 | `C2G_RewardChapterGift` | pedido | G2C_RewardChapterGift |  |  | int GoodId |
| 10228 | `G2C_RewardChapterGift` | resposta | C2G_RewardChapterGift |  |  |  |
| 10229 | `PlayerChapterData` | dado |  |  |  | int GroupId; int GiftLevel; List<int> GiftIds; List<long> ExpireTime |
| 10230 | `C2G_PlayerChapterRefresh` | pedido | G2C_PlayerChapterRefresh |  |  |  |
| 10231 | `G2C_PlayerChapterRefresh` | resposta | C2G_PlayerChapterRefresh |  |  |  |
| 10232 | `C2G_TimeLimitedChallengesRefresh` | pedido | G2C_TimeLimitedChallengesRefresh |  |  |  |
| 10233 | `G2C_TimeLimitedChallengesRefresh` | resposta | C2G_TimeLimitedChallengesRefresh |  |  |  |
| 10234 | `C2G_RewardTimeLimitedChallenges` | pedido | G2C_RewardTimeLimitedChallenges |  |  | int ActivityId |
| 10235 | `G2C_RewardTimeLimitedChallenges` | resposta | C2G_RewardTimeLimitedChallenges |  |  |  |
| 10236 | `G2C_PlayerTimeLimitedChallengesData` | mensagem |  | G2C_PlayerTimeLimitedChallengesDataHandler |  | PlayerTimeLimitedChallengesData PlayerTimeLimitedChallengesData |
| 10237 | `ChallengeTask` | dado |  |  |  | int Id; int Type; int Param; int FinishCount; bool IsFinish; int Rate |
| 10238 | `G2C_PlayerTimeLimitedChallengesUpdate` | mensagem |  | G2C_PlayerTimeLimitedChallengesUpdateHandler |  | PlayerTimeLimitedChallengesData PlayerTimeLimitedChallengesData |
| 10239 | `PlayerTimeLimitedChallengesData` | dado |  |  |  | int ActivityId; List<ChallengeTask> ChallengeTasks; long ExpireTime; int Score; int RewardCount; int GroupRankId; int GiftId; long Date; int GroupId; int FinishScore; List<ServerPackItem> ServerPackItems |
| 10240 | `C2G_RewardTimeLimitedChallengesTask` | pedido | G2C_RewardTimeLimitedChallengesTask |  |  | int TaskId; int ActivityId; long ExpireTime; int GroupRankId |
| 10241 | `G2C_RewardTimeLimitedChallengesTask` | resposta | C2G_RewardTimeLimitedChallengesTask |  |  |  |
| 10242 | `C2G_EnterDifficultGame` | pedido | G2C_EnterDifficultGame |  | FightHelper.EnterDifficultGame | int EnemyCount; int DifficultId; int ChapterId; bool IsCleared |
| 10243 | `G2C_EnterDifficultGame` | resposta | C2G_EnterDifficultGame |  |  | int CalcBaseAtkWithoutBuff; int CalcEquipAtkWithoutBuff; int CalcEquipBaseAtkWithoutBuff; List<RegionMonsterInfo> regionMonsterInfos |
| 10244 | `C2G_KillDifficultEnemy` | pedido | G2C_KillDifficultEnemy |  | FightHelper.KillDifficultEnemy | int EnemyId; bool IsBoss; int InstanceId |
| 10245 | `G2C_KillDifficultEnemy` | resposta | C2G_KillDifficultEnemy |  |  | int Gold; int Diamond; int Exp; List<ItemInfo> Items; List<int> EquipsUid; int CalcBaseAtkWithoutBuff; int CalcEquipAtkWithoutBuff; int CalcEquipBaseAtkWithoutBuff |
| 10246 | `C2G_EndDifficultGame` | pedido | G2C_EndDifficultGame |  |  | long Score; int Stage; int BudCount; int PerfectSkillCount; int SkillCount |
| 10247 | `G2C_EndDifficultGame` | resposta | C2G_EndDifficultGame |  |  | int DifficultId; bool IsPass; bool IsReplay; int Gold; int Diamond; int Exp; List<ItemInfo> Items; List<int> EquipsUid; int PiggyDiamond; int BpExp; int RegionId |
| 10248 | `G2C_DifficultUpdate` | mensagem |  | G2C_DifficultUpdateHandler |  | PlayerRegion playerRegion |
| 10249 | `C2G_UpdateEnemyCount` | pedido | G2C_UpdateEnemyCount |  | FightHelper.UpdateEnemyCount | int EnemyCount |
| 10250 | `G2C_UpdateEnemyCount` | resposta | C2G_UpdateEnemyCount |  |  |  |
| 10251 | `DailyShopItemData` | dado |  |  |  | int GoodsId; int GoodsNum; int Quality; int GoodsType; int GoodsPrice; short Discount; short Times; List<int> BuyWay |
| 10252 | `G2C_DailyShopData` | mensagem |  | G2C_DailyShopDataHandler |  | List<DailyShopItemData> Goods; long NextRefreshTime; int ToDayRefreshTimes |
| 10253 | `C2G_RefreshDailyShop` | pedido | G2C_RefreshDailyShop |  |  |  |
| 10254 | `G2C_RefreshDailyShop` | resposta | C2G_RefreshDailyShop |  |  |  |
| 10255 | `C2G_BuyDailyShop` | pedido | G2C_BuyDailyShop |  |  | int Index |
| 10256 | `G2C_BuyDailyShop` | resposta | C2G_BuyDailyShop |  |  | int Index |
| 10257 | `C2G_UpdateEnemyCountForDifficult` | pedido | G2C_UpdateEnemyCountForDifficult |  | FightHelper.UpdateEnemyCountForDifficult | int EnemyCount; int DifficultId; int ChapterId |
| 10258 | `G2C_UpdateEnemyCountForDifficult` | resposta | C2G_UpdateEnemyCountForDifficult |  |  |  |
| 10259 | `PlayerRegionData` | dado |  |  |  | List<PlayerChapterData> PlayerChapterDatas; RegionChallengeData ChallengeData; SideEnemyKillData SideEnemyKillData; SideSkillSchoolData SideSkillSchoolData |
| 10260 | `C2G_UnionSearch` | pedido | G2C_UnionSearch |  |  | string KeyWord; long UnionId |
| 10261 | `G2C_UnionSearch` | resposta | C2G_UnionSearch |  |  | List<UnionDataDTO> UnionDataDTO |
| 10262 | `UnionData` | dado |  |  |  | string Name; List<long> PlayerMember; int MaxMember; string HelloWord; int Icon; string Introduce; int State; int JoinLevel; long Creator; long UnionId |
| 10263 | `UnionDataDTO` | dado |  |  |  | List<UnionMember> UnionMembers; UnionInfo UnionInfo |
| 10264 | `UnionInfo` | dado |  |  |  | string Name; int MaxMember; string HelloWord; long TotalScore; int Icon; string Introduce; int State; int JoinLevel; long Creator; long UnionId |
| 10265 | `UnionMember` | dado |  |  |  | long PlayerId; int Icon; int IconFrame; int Position; long Score; int PraiseCount; string Name; int HelpedCount |
| 10266 | `C2G_UnionJoin` | pedido | G2C_UnionJoin |  |  | long UnionId |
| 10267 | `G2C_UnionJoin` | resposta | C2G_UnionJoin |  |  |  |
| 10268 | `C2G_UnionCreate` | pedido | G2C_UnionCreate |  |  | string Name; int Icon; string HelloWord; string Introduce; int State; int JoinLevel; int Type; long UnionId |
| 10269 | `G2C_UnionCreate` | resposta | C2G_UnionCreate |  |  | long UnionId |
| 10270 | `C2G_UnionDisMiss` | pedido | G2C_UnionDisMiss |  |  | long UnionId |
| 10271 | `G2C_UnionDisMiss` | resposta | C2G_UnionDisMiss |  |  |  |
| 10272 | `C2G_UnionMessage` | pedido | G2C_UnionMessage |  |  | int Type |
| 10273 | `G2C_UnionMessage` | resposta | C2G_UnionMessage |  |  |  |
| 10274 | `G2C_UnionMessageUpdate` | mensagem |  | G2C_UnionMessageUpdateHandler |  | List<UnionMessage> UnionMessage |
| 10275 | `G2C_UnionMessageData` | mensagem |  | G2C_UnionMessageDataHandler |  | List<UnionMessage> UnionMessage |
| 10276 | `UnionMessage` | dado |  |  |  | int Type; UnionMessagePlayerData From; int Param; int Param2; long Time; List<long> HelpedList; bool Expired |
| 10277 | `C2G_UnionHelp` | pedido | G2C_UnionHelp |  |  | long PlayerId |
| 10278 | `G2C_UnionHelp` | resposta | C2G_UnionHelp |  |  |  |
| 10279 | `C2G_UnionExit` | pedido | G2C_UnionExit |  |  |  |
| 10280 | `G2C_UnionExit` | resposta | C2G_UnionExit |  |  |  |
| 10281 | `G2C_UnionInfoUpdate` | mensagem |  | G2C_UnionInfoUpdateHandler |  | UnionInfo UnionInfo |
| 10282 | `C2G_UnionScoreRefresh` | pedido | G2C_UnionScoreRefresh |  |  |  |
| 10283 | `G2C_UnionScoreRefresh` | resposta | C2G_UnionScoreRefresh |  |  | long Score; List<long> Members; List<long> MemberScores; List<int> HelpedCount |
| 10284 | `G2C_UnionMemberUpdate` | mensagem |  | G2C_UnionMemberUpdateHandler |  | List<UnionMember> UnionMembers |
| 10285 | `G2C_UnionData` | mensagem |  | G2C_UnoinDataHandler |  | UnionDataDTO UnionDataDTO |
| 10286 | `ToClientGameItem` | dado |  |  |  | string ItemId; string ItemType; int Count; List<string> CustomFields; List<string> CustomFieldValues |
| 10287 | `ToClientGameAttribute` | dado |  |  |  | string PropertyId; int Count; List<string> CustomFields; List<string> CustomFieldValues |
| 10288 | `ToClientProductItem` | dado |  |  |  | string GameProductId; string GameProductType; string MarketProductId; string MarketProductType; string PriceString; float Price; int PurchasedCount; int PurchasedLimit; List<ToClientGameItem> Items; List<ToClientGameItem> Bonuses; List<ToClientGameAttribute> Attributes |
| 10289 | `PlayerHeroGiftGroup` | dado |  |  |  | int HeroId; List<PlayerHeroGiftData> PlayerHeroGiftData |
| 10290 | `G2C_PlayerHeroGiftGroupData` | mensagem |  | G2C_PlayerHeroGiftGroupDataHandler |  | List<PlayerHeroGiftGroup> PlayerHeroGiftGroup |
| 10291 | `G2C_PlayerHeroGiftGroupUpdate` | mensagem |  | G2C_PlayerHeroGiftGroupUpdateHandler |  | PlayerHeroGiftGroup PlayerHeroGiftGroup |
| 10292 | `C2G_HeroGift` | pedido | G2C_HeroGift |  |  |  |
| 10293 | `G2C_HeroGift` | resposta | C2G_HeroGift |  |  |  |
| 10294 | `G2C_HeroGiftData` | mensagem |  | G2C_HeroGiftDataHandler |  | List<HeroGiftGroup> HeroGiftGroup |
| 10295 | `HeroGiftGroup` | dado |  |  |  | int HeroId; List<HeroGiftData> HeroGiftData; int UnlockType |
| 10296 | `HeroGiftData` | dado |  |  |  | int GiftId; int RewardType; List<ToClientGameItem> Items |
| 10297 | `C2G_RewardHeroGift` | pedido | G2C_RewardHeroGift |  |  | int Index; int HeroId |
| 10298 | `G2C_RewardHeroGift` | resposta | C2G_RewardHeroGift |  |  |  |
| 10299 | `PlayerHeroGiftData` | dado |  |  |  | int Index; long LastBuyTime |
| 10300 | `PlayerGiftData` | dado |  |  |  | List<PlayerHeroGiftGroup> PlayerHeroGiftGroup |
| 10301 | `C2G_AcceptChallenge` | pedido | G2C_AcceptChallenge |  |  |  |
| 10302 | `G2C_AcceptChallenge` | resposta | C2G_AcceptChallenge |  |  |  |
| 10303 | `ChallengeRewardData` | dado |  |  |  | List<ServerPackItem> Rewards |
| 10304 | `C2G_ClaimChallengeReward` | pedido | G2C_ClaimChallengeReward |  |  |  |
| 10305 | `G2C_ClaimChallengeReward` | resposta | C2G_ClaimChallengeReward |  |  |  |
| 10306 | `G2C_ChallengeRegionStatus` | mensagem |  | G2C_ChallengeRegionStatusHandler |  | int RegionId; bool Accepted; int ChallengeTimes; bool Completed; long ExpiryTime; List<ChallengeRewardData> Rewards |
| 10307 | `RegionChallengeData` | dado |  |  |  | int RegionId; bool Accepted; bool Completed; int ChallengeTimes; long ExpiryTime |
| 10308 | `PublicGiftData` | dado |  |  |  | int GiftId; int RewardType; List<ToClientGameItem> Items |
| 10309 | `G2C_IapDiamond` | mensagem |  | G2C_IAPHandler |  | List<ToClientProductItem> ToClientProductItem |
| 10310 | `C2G_AcceptSideTask` | pedido | G2C_AcceptSideTask |  | TimeLimitChallengeHelper.AcceptSideTask | int TaskId |
| 10311 | `G2C_AcceptSideTask` | resposta | C2G_AcceptSideTask |  |  | string Res |
| 10312 | `SideQuestDataDto` | dado |  |  |  | int Score; long ExpiryTime; bool Accepted; List<PublicTaskRewardData> PublicTaskRewardData |
| 10313 | `C2G_RewardSideQuest` | pedido | G2C_RewardSideQuest |  |  | int Index |
| 10314 | `G2C_RewardSideQuest` | resposta | C2G_RewardSideQuest |  |  |  |
| 10315 | `G2C_SideQuestDataUpdate` | mensagem |  |  |  | SideQuestDataDto SideQuestDataDto |
| 10316 | `G2C_SideQuestDataDto` | mensagem |  | G2C_SideQuestDataDtoHandler |  | SideQuestDataDto SideQuestDataDto |
| 10317 | `SideBossKillDataDto` | dado |  |  |  | int Score; long ExpiryTime; bool Accepted; List<PublicTaskRewardData> PublicTaskRewardData |
| 10318 | `G2C_SideBossKillDataDto` | mensagem |  | G2C_SideBossKillDataDtoHandler |  | SideBossKillDataDto SideBossKillDataDto |
| 10319 | `G2C_SideBossKillDataUpdate` | mensagem |  |  |  | SideBossKillDataDto SideBossKillDataDto |
| 10320 | `C2G_RewardSideBossKill` | pedido | G2C_RewardSideBossKill |  |  | int Index |
| 10321 | `G2C_RewardSideBossKill` | resposta | C2G_RewardSideBossKill |  |  |  |
| 10322 | `SideEnemyKillData` | dado |  |  |  | int Score; List<SmallBpData> SmallBpData; long StartTime; bool Accepted; List<bool> CanReward |
| 10323 | `SmallBpData` | dado |  |  |  | List<bool> Rewarded |
| 10324 | `SmallBpDataDto` | dado |  |  |  | List<bool> Rewarded; int Target; List<ChallengeRewardData> Rewards; List<int> RewardType |
| 10325 | `SideEnemyKillDataDto` | dado |  |  |  | int Score; List<SmallBpDataDto> SmallBpDataDto; long ExpiryTime; bool Accepted; List<bool> CanReward |
| 10326 | `C2G_RewardSideEnemyKill` | pedido | G2C_RewardSideEnemyKill |  |  | int UprightIndex; int AcrossIndex |
| 10327 | `G2C_RewardSideEnemyKill` | resposta | C2G_RewardSideEnemyKill |  |  |  |
| 10328 | `G2C_SideEnemyKillDataUpdate` | mensagem |  |  |  | SideEnemyKillDataDto SideEnemyKillDataDto |
| 10329 | `G2C_SideEnemyKillDataDto` | mensagem |  | G2C_SideEnemyKillDataDtoHandler |  | SideEnemyKillDataDto SideEnemyKillDataDto |
| 10330 | `SideSkillSchoolData` | dado |  |  |  | List<int> RewardIndex; long StartTime; bool Accepted; SkillSchoolCoin SkillSchoolCoin |
| 10331 | `SkillSchoolCoin` | dado |  |  |  | int SkillCount; int CoinNum; int RewardCount |
| 10332 | `SkillSchoolCoinDto` | dado |  |  |  | int SkillCount; int CoinNum; int RewardCount; List<int> FinishScore; List<int> RewardCoinNum |
| 10333 | `SideSkillSchoolDataDto` | dado |  |  |  | List<int> RewardIndex; long ExpiryTime; bool Accepted; List<int> Target; List<ChallengeRewardData> Rewards; SkillSchoolCoinDto SkillSchoolCoinDto |
| 10334 | `C2G_RewardSideSkillSchool` | pedido | G2C_RewardSideSkillSchool |  |  |  |
| 10335 | `G2C_RewardSideSkillSchool` | resposta | C2G_RewardSideSkillSchool |  |  |  |
| 10336 | `C2G_RewardSideSkillSchoolCoin` | pedido | G2C_RewardSideSkillSchoolCoin |  |  |  |
| 10337 | `G2C_RewardSideSkillSchoolCoin` | resposta | C2G_RewardSideSkillSchoolCoin |  |  |  |
| 10338 | `G2C_SideSkillSchoolDataUpdate` | mensagem |  | G2C_SideSkillSchoolDataUpdateHandler |  | SideSkillSchoolDataDto SideSkillSchoolDataDto |
| 10339 | `G2C_SideSkillSchoolDataDto` | mensagem |  | G2C_SideSkillSchoolDataDtoHandler |  | SideSkillSchoolDataDto SideSkillSchoolDataDto |
| 10340 | `G2C_SideTaskList` | mensagem |  | G2C_SideTaskListHandler |  | List<SideTaskAcceptData> SideTaskAcceptData |
| 10341 | `SideTaskAcceptData` | dado |  |  |  | int TaskId; long EndTime; string ResName |
| 10342 | `UnionIconData` | dado |  |  |  | List<int> IconId; List<string> IconRes |
| 10343 | `UnionMessagePlayerData` | dado |  |  |  | long PlayerId; long Param; int Param2; string Param3; string Param4 |
| 10344 | `PublicTaskRewardData` | dado |  |  |  | List<ServerPackItem> Rewards; long Target; bool Rewarded |
| 10345 | `C2G_UpgradeEquipOneKey` | pedido | G2C_UpgradeEquipOneKey |  |  | int EquipUid |
| 10346 | `G2C_UpgradeEquipOneKey` | resposta | C2G_UpgradeEquipOneKey |  |  |  |
| 10347 | `G2C_UnionHelpUpdate` | mensagem |  | G2C_UnionHelpUpdateHandler |  | long PlayerId; int Param; int Param2; long Time; List<long> HelpedList; bool Expired |
| 10348 | `G2C_Tips` | mensagem |  | G2C_TipsHanlder |  | string Content; List<string> StrParams; int Type |
| 10349 | `G2C_UnionCfg` | mensagem |  | G2C_UnionCfgHandler |  | int ChatCd; int AskCd; int CoinNum; UnionIconData UnionIconData; int NameByteLimit; int IntroduceByteLimit; int MessageByteLimit |
| 10350 | `G2C_NewChapterGiftData` | mensagem |  | G2C_NewChapterGiftDataHanlder |  | List<NewChapterGiftGroupDto> NewChapterGiftGroupDto |
| 10351 | `NewChapterGiftGroupDto` | dado |  |  |  | List<NewChapterGiftDto> NewChapterGiftDto; int ChapterId |
| 10352 | `G2C_NewChapterGiftDataUpdate` | mensagem |  | G2C_NewChapterGiftDataUpdateHanlder |  | List<NewChapterGiftGroupDto> NewChapterGiftGroupDto; int Type |
| 10353 | `C2G_RewardNewChapterGift` | pedido | G2C_RewardNewChapterGift |  |  | int ChapterId; int Index |
| 10354 | `G2C_RewardNewChapterGift` | resposta | C2G_RewardNewChapterGift |  |  |  |
| 10355 | `C2G_GetMoreNewChapterGift` | pedido | G2C_GetMoreNewChapterGift |  |  | int Start; int End |
| 10356 | `G2C_GetMoreNewChapterGift` | resposta | C2G_GetMoreNewChapterGift |  |  |  |
| 10357 | `NewChapterGiftDto` | dado |  |  |  | int RewardType; bool Rewarded; List<ToClientGameItem> ToClientGameItem; int GiftId; int OffsShow |
| 10358 | `C2G_UnionRewardHelp` | pedido | G2C_UnionRewardHelp |  | UnionHelper.UnionRewardHelp |  |
| 10359 | `G2C_UnionRewardHelp` | resposta | C2G_UnionRewardHelp |  |  |  |
| 10360 | `C2G_PublishBountyOrder` | pedido | G2C_PublishBountyOrder |  | BountyOrderHelper.PublishBountyOrder | int ItemId |
| 10361 | `G2C_PublishBountyOrder` | resposta | C2G_PublishBountyOrder |  |  |  |
| 10362 | `C2G_OpenBountyOrder` | pedido | G2C_OpenBountyOrder |  | BountyOrderHelper.OpenBountyOrder | long BountyOrderId |
| 10363 | `G2C_OpenBountyOrder` | resposta | C2G_OpenBountyOrder |  |  |  |
| 10364 | `G2C_BountyOrderData` | mensagem |  | G2C_BountyOrderDataHandler |  | BountyOrderRoom BountyOrderRoom |
| 10365 | `BountyOrderPlayer` | dado |  |  |  | long PlayerId; long Damage; int State; int Icon; int IconFrame; string Name; long OnTimeDamage |
| 10366 | `G2C_BountyOrderDataUpdate` | mensagem |  | G2C_BountyOrderDataUpdateHanldler |  | long BountyOrderId; long BossLeftHp; List<BountyOrderPlayer> BountyOrderPlayer; int State; int Type |
| 10367 | `BountyOrderRoom` | dado |  |  |  | long BountyOrderId; long BossHp; long BossLeftHp; int State; List<BountyOrderPlayer> BountyOrderPlayer; int MaxMember; long BossRunTime; int Type; int ItemId; PlayerInfo FromPlayer |
| 10368 | `C2G_EnterBountyOrder` | pedido | G2C_EnterBountyOrder |  | FightHelper.EnterBountyOrder | int UnionId; long BountyOrderId |
| 10369 | `G2C_EnterBountyOrder` | resposta | C2G_EnterBountyOrder |  |  |  |
| 10370 | `C2G_EndBountyOrder` | pedido | G2C_EndBountyOrder |  | FightHelper.EndBountyOrder | long Damage; int State; bool IsPass |
| 10371 | `G2C_EndBountyOrder` | resposta | C2G_EndBountyOrder |  |  | long BountyOrderId; long BossLeftHp |
| 10372 | `BountyOrderBossInfo` | dado |  |  |  | int ItemId; int Quality; int StarLevel; string Icon; long Duration; int FragmentNum; int FragmentId; int RegionId; string Language |
| 10373 | `G2C_PlayerBountyOrderDataInit` | mensagem |  | G2C_PlayerBountyOrderDataInitHandler |  | List<PlayerBountyOrderData> PlayerBountyOrderData |
| 10374 | `G2C_PlayerBountyOrderDataUpdate` | mensagem |  | G2C_PlayerBountyOrderDataUpdateHandler |  | List<PlayerBountyOrderData> PlayerBountyOrderData |
| 10375 | `PlayerBountyOrderData` | dado |  |  |  | int ItemId; long BountyOrderId; int State; string FromName; int FromIcon; int FromIconFrame; int Rewarded; int JoinPlayerNum; long BossMaxHp; long BossLeftHp; long ExpiryTime |
| 10376 | `C2G_BountyOrderPing` | pedido | G2C_BountyOrderPing |  | BountyOrderHelper.BountyOrderPing | long BountyOrderId |
| 10377 | `G2C_BountyOrderPing` | resposta | C2G_BountyOrderPing |  |  |  |
| 10378 | `C2G_UnionKickPlayer` | pedido | G2C_UnionKickPlayer |  | UnionHelper.UnionKickPlayer | long PlayerId |
| 10379 | `G2C_UnionKickPlayer` | resposta | C2G_UnionKickPlayer |  |  |  |
| 10380 | `C2G_RewardBountyOrder` | pedido | G2C_RewardBountyOrder |  | BountyOrderHelper.RewardBountyOrder | long BountyOrderId |
| 10381 | `G2C_RewardBountyOrder` | resposta | C2G_RewardBountyOrder |  |  |  |
| 10382 | `C2G_PlayerBountyOrderData` | pedido | G2C_PlayerBountyOrderData |  |  |  |
| 10383 | `G2C_PlayerBountyOrderData` | resposta | C2G_PlayerBountyOrderData |  |  |  |
| 10384 | `G2C_AllBountyOrderInfo` | mensagem |  | G2C_AllBountyOrderInfoHandler |  | List<BountyOrderBossInfo> BountyOrderBossInfo |
| 10385 | `G2C_BountyOrderMessageUpdate` | mensagem |  | G2C_BountyOrderMessageUpdateHandler |  | long BountyOrderId; int Param; bool Expired |
| 10386 | `C2G_NewSignIn` | pedido | G2C_NewSignIn |  |  | int Day |
| 10387 | `G2C_NewSignIn` | resposta | C2G_NewSignIn |  |  | int Day |
| 10388 | `C2G_SumSignIn` | pedido | G2C_SumSignIn |  |  | int Count |
| 10389 | `G2C_SumSignIn` | resposta | C2G_SumSignIn |  |  | int Count |
| 10390 | `C2G_UpdateBountyOrderFightData` | pedido | G2C_UpdateBountyOrderFightData |  |  | long Damage |
| 10391 | `G2C_UpdateBountyOrderFightData` | resposta | C2G_UpdateBountyOrderFightData |  |  |  |
| 10392 | `G2C_BountyOrderPlayerFightDataUpdate` | mensagem |  | G2C_BountyOrderPlayerFightDataUpdateHandler |  | long BountyOrderId; long PlayerId; int Type; long Value |
| 10393 | `PlayerInfo` | dado |  |  |  | int Icon; int IconFrame; string Name; long Id |
| 10394 | `G2C_OfferRewardListCfg` | mensagem |  | G2C_OfferRewardListCfgHandler |  | List<OfferReward> OfferRewardList |
| 10395 | `OfferReward` | dado |  |  |  | int Id; int Equipment; int ItemId; int Quality; int IsLeader |

## Camada antiga C2S_/S2C_ (163 classes, sem namespace)

| classe | campos |
|---|---|
| `C2S_Account_Auth` | AccountAuthData data |
| `C2S_Activity_Fight_Result` | ActivityFightResult data |
| `C2S_Artifact_Fuse` | ArtifactFuseReq data |
| `C2S_Artifact_Star_Up` | ArtifactStarUpReq data |
| `C2S_Artifact_Upgrade` | ArtifactUpgradeReq data |
| `C2S_Bind_Account` | string acc; string pwd; string openid |
| `C2S_Break_Equip_Data` | int[] equip_uids |
| `C2S_Buy_Hero` | int ad_buy; int hero_id |
| `C2S_Buy_Hero_Badge` | BuyHeroBadge data |
| `C2S_Buy_Treasure_Box` | BuyTreasure data |
| `C2S_Change_Hero` | ChangeHero data |
| `C2S_Change_Mission_Data` | MssionPosData data |
| `C2S_Check_Time_Gain` |  |
| `C2S_Day_Sign_In` | DaySignInData data |
| `C2S_Enter_Fight` | EnterFight data |
| `C2S_Equip_Compound_Data` | int ad; int equip_uid; int equip_uid_cost1; int equip_uid_cost2 |
| `C2S_Equip_Hero` | int hero_id |
| `C2S_Equip_One_Key_Compound_Data` |  |
| `C2S_Equip_Upgrade_Data` | int equip_uid |
| `C2S_Fight_Result` | FightResult data |
| `C2S_GM` | GMAddItem data |
| `C2S_GainHangUpRewards` | C2S_GainHangUpRewardsData data |
| `C2S_GainHangUpRewardsData` | int type |
| `C2S_Get_Account` | string pwd; string openid |
| `C2S_Get_Achievement_Reward` | GetAchievementReward data |
| `C2S_Get_Adventure_List` |  |
| `C2S_Get_Adventure_Reward` | GetAdventureReward data |
| `C2S_Get_Endless_Record` |  |
| `C2S_Get_Endless_Shop` |  |
| `C2S_Get_Mail_Reward` | OpenMail data |
| `C2S_Get_Mission_Data` | GetMssionData data |
| `C2S_Get_Mission_Reward_Data` | MssionPosData data |
| `C2S_Get_Player_Info` | ReqPlayerInfo data |
| `C2S_Get_Random_Name` |  |
| `C2S_Get_Random_Shop` |  |
| `C2S_Get_Scene_Progress_Reward` | int region; int index; int is_double |
| `C2S_Get_Time_Gain` | TimeGain data |
| `C2S_Hero_Up_Star` | HeroUpgradeReq data |
| `C2S_Hero_Upgrade` | HeroUpgradeReq data |
| `C2S_InquireGainHangUpRewards` |  |
| `C2S_Login` | PlayerLoginData data |
| `C2S_Mail_Count` |  |
| `C2S_Mail_List` |  |
| `C2S_Open_Mail` | OpenMail data |
| `C2S_Open_Region_Chest` |  |
| `C2S_Piggy_Bank` | C2S_Piggy_Bank_Data data |
| `C2S_Piggy_Bank_Active` | C2S_Piggy_Bank_Active_Data data |
| `C2S_Piggy_Bank_Active_Data` | int pb_lv |
| `C2S_Piggy_Bank_Data` | int pb_val |
| `C2S_Piggy_Bank_Receive` | C2S_Piggy_Bank_Receive_Data data |
| `C2S_Piggy_Bank_Receive_Data` | int buy |
| `C2S_Purchase_Verify` | PurchaseVerify data |
| `C2S_Quit_Pvp_Match` |  |
| `C2S_Rank_Data` | RankReq data |
| `C2S_Record_Ad_Count` | AdCount data |
| `C2S_Record_Region_Score` | RegionScore data |
| `C2S_Rename` | Rename data |
| `C2S_Request_Achievement_Task_Progress` | C2S_Request_Achievement_Task_Progress_Data data |
| `C2S_Request_Achievement_Task_Progress_Data` | int task_id |
| `C2S_Resurgence` | int type |
| `C2S_Roll_Turntable` | int turntable_id |
| `C2S_Start_Adventure` | StartAdventure data |
| `C2S_Start_Pvp_Match` | StartPvpMatch data |
| `C2S_Sync_Endless_Fight` | SyncEndlessFight data |
| `C2S_Talent_Tree_Active_Node` | ActiveTalentNode data |
| `C2S_Talent_Tree_Reset` |  |
| `C2S_Talent_Upgrade_Data` | int talent_id |
| `C2S_Update_Achievement_Task_Progress` | C2S_Update_Achievement_Task_Progress_Data data |
| `C2S_Update_Achievement_Task_Progress_Data` | int task_type; int value; int is_add |
| `C2S_Update_Endless_Record` | EndlessRecordData data |
| `C2S_Update_Endless_Shop` | RandomShopData data |
| `C2S_Update_Fight_Data` | UpdateFightData data |
| `C2S_Update_Guide` | GuideInfo data |
| `C2S_Update_Hard_Info` | string udid; string mac; string imei; string idfa; string account_id; string device_model; int screen_length; int screen_width; int group_id; string os_version; string network_type; string app_channel; string app_version; string platform_tag |
| `C2S_Update_Json` | JsonProtocolData data |
| `C2S_Update_Mission_Data` | UpdateMssionData data |
| `C2S_Update_Random_Shop` | RandomShopData data |
| `C2S_Update_Server_Time` |  |
| `C2S_Wear_Equip_Data` | int equip_uid; int part |
| `S2C_Account_Auth` | int valid |
| `S2C_Achievement_Task_Data` | int[] tasks_id; int[] progress; int[] states |
| `S2C_Activity_Data` | long rank_reset; int scene_lv; int[] activity_id; int[] chanllenge_time |
| `S2C_Activity_Fight_Result_Succeed` | int max_score; int reward_id; int gold_num; int diamond_num; int gain_exp; int[] item_id; int[] item_num |
| `S2C_Activity_Open_State` | ActivityOpen[] list |
| `S2C_Ad_Display_Count` | string[] ad_keys; int[] counts; int[] total_counts; int ad_accu |
| `S2C_AddItemData` | PlayerDataItems data |
| `S2C_Adventure_Data_List` | AdventureData[] list |
| `S2C_Adventure_Get_Reward` | int region_id; int hero_id; int ret; ServerRewardItem[] awards |
| `S2C_Adventure_Start_Ret` | int region_id; int hero_id; int end_time |
| `S2C_Adventure_State` | int dot |
| `S2C_Bind_Account` | string msg; int code; BindAccountData data |
| `S2C_Break_Equip_Data` | int equip_id; int equip_level; int equip_quality; int coin; int reward_id; int reward_count |
| `S2C_Buy_Treasure_Chest_Succeed_Data` | int way; int chest_id; int[] content_ids; int local |
| `S2C_Change_Hero_Succeed` |  |
| `S2C_Compound_Equip_Succeed` | int one_key; int[] equip_uid; int[] cost_equip_ids; int[] cost_equip_lvs; int[] cost_equip_qualitys |
| `S2C_DeleteItemData` | PlayerDataItems data |
| `S2C_Delete_Equip` | int[] equip_uids |
| `S2C_Endless_Match_Countdown` | float second |
| `S2C_Endless_Match_Other_Player_Join` | EndlessMatchPlayer player_info; int pos |
| `S2C_Endless_Match_Other_Player_Quit` | long pid; int pos |
| `S2C_Endless_Match_Ret` | int code; string msg; int pos |
| `S2C_Endless_Match_Successful` | int match_type; int map_id; int match_id; EndlessMatchPlayer[] players; int seed; long svr_time |
| `S2C_Endless_Pvp_Fight_Result` | int match_type; int map_id; int match_id; int match_duration; PvpResultMenberInfo[] ranks; int gain_num |
| `S2C_Endless_Score_Data` | int next_week_rank_reset_time; long record_score; int reward_day; int[] gain_ids |
| `S2C_Endless_Shop_List` | int refresh; RandomShopItemData[] goods |
| `S2C_Endless_Transpond` | long pid; int h; int t; int s; long f |
| `S2C_Enter_Fight_Succeed` | int activity_id; int[] heros |
| `S2C_Fight_Record_Data` | string fight_id; int region_id; int level_id; int brick_num; int gold_num; int[] item_id; int[] item_num; int[] buff_id; int[] dead_heros; int[] heros; int[] hero_score; int cur_hero_score |
| `S2C_Fight_Result_Succeed` | string fight_id; int gold_num; int diamond_num; int gain_exp; int[] item_id; int[] item_num; int[] equip_uid; int region_id; int stage; int result; int new_record; int first_clear_record_times |
| `S2C_GainRewards` | int type; int proto; int[] items; int[] counts; int[] types |
| `S2C_Gain_Scene_Progress_Reward_Succeed` | int region; int index; int reward_id; int is_double |
| `S2C_Get_Account` | string msg; int code; AccountData data |
| `S2C_Get_Achievement_Reward_Return` | int box_reward_level; int box_extra_reward_level |
| `S2C_Get_Random_Name` | string nick |
| `S2C_HangUpRewards` | int start_time; int ad_count; int diamond_count; int[] items; int[] counts; int type |
| `S2C_Hero_Badges` | HeroBadgeData[] badges |
| `S2C_Hero_Unique_Skills` | int[] own_skills |
| `S2C_Hero_Upgrade` | HeroUpgradeResp data |
| `S2C_Init_Achievement_Data` | int box_level; int box_points; int purchase; int box_reward_level; int box_extra_reward_level; int[] achieve_tab; int[] achieve_level; int[] achieve_value; int next_achieve_rest_time |
| `S2C_Init_Day_Sign_In_Data` | int[] sign_days; int[] extra_sign_days; int now_day; int dot |
| `S2C_Login` | string msg; int code; LoginData data |
| `S2C_Mail_Count` | int unread; int total_num |
| `S2C_Mail_Get_Reward_Resp` | int id; int ok |
| `S2C_Mail_List` |  |
| `S2C_Mail_Open_Resp` | int id; int ok |
| `S2C_Mission_Data` | int[] taskids; int[] nums; int[] states; int[] tids |
| `S2C_Other_Player_Data` | int game_time; int skill_refresh; int kill_mon; int kill_boss; long all_score; int rank_record; string name; long pid; int[] hero_id; int[] hero_star; int[] hero_lv; int lv; int exp; int[] equip_id; int[] equip_quality; int[] equip_lv; int cumulative_login_days; int last_login_day |
| `S2C_Piggy_Bank` | int pb_lv; int pb_val; int cd |
| `S2C_Piggy_Bank_Result` | int code; int id; string msg |
| `S2C_PlayerAccountData` | int reg_time; int hp_next_recover; int timestamp; int is_new; int next_ad_chest |
| `S2C_PlayerAllData` | PlayerAllData data |
| `S2C_PlayerArtifactData` | int[] artifact_uni_ids; int[] artifact_ids; int[] artifact_lvs; int[] artifact_exp; int[] artifact_stars |
| `S2C_PlayerArtifactFuseData` | int[] artifact_uni_ids; int[] fuse_lvs; int[] fuse_exp |
| `S2C_PlayerHeroData` | int equip_hero_id; int[] hero_ids; int[] hero_lvs; int[] hero_star |
| `S2C_PlayerItemData` | int[] item_ids; int[] item_nums |
| `S2C_PlayerValueData` | string[] ivk; int[] iv; string[] fvk; float[] fv; string[] svk; string[] sv |
| `S2C_Player_Equip_Data` | int[] equip_uids; int[] equip_ids; int[] equip_lvs; int[] equip_qualitys; int[] equip_part; int[] wear_equip_uids |
| `S2C_Power_Recover` |  |
| `S2C_Power_Recover_Resp` | int add_hp; int now_hp; int hp_next_recover |
| `S2C_Property_Change_Notify` | int current; int change; int attr_type |
| `S2C_Purchase_History_Data` | string[] history; int[] iap_ids; int[] iap_nums |
| `S2C_Purchase_Verify_Data` | int state; int iap_id; string product_id; string transaction_id |
| `S2C_Random_Shop_List` | RandomShopItemData[] goods |
| `S2C_Rank_Data` | int rank_id; RankData[] toprank; RankData[] otherinfo; long mypid; int myrank |
| `S2C_RegAdult` | string msg; int code; RegAdultData data |
| `S2C_Region_Challenge_Record` | int daily_region_count |
| `S2C_Region_Rank_Info` | RegionRankInfo[] list |
| `S2C_Rename_Resp` | string errMsg; int ok |
| `S2C_Resurgence_Succeed` | int type; int cost; float resurgence_hp |
| `S2C_Roll_Turntable_Result` | int turntable_id; int reward_index |
| `S2C_Scene_Progress_Data` | int cur_region; float cur_region_progress; int cur_select_region; int[] progress_reward; int[] progress_reward_id; long[] region_score_record; int[] first_reward_status; int[] kill_boss_status |
| `S2C_Shop_Chest_State` | ShopChestState[] list |
| `S2C_Talent_Data` | int upgrade_num; int extra_upgrade_num; int[] sub_types; int[] lvs; int[] roll_sub_types; int[] lv_up_sub_types |
| `S2C_Talent_Tree_Active_Node_Succeed_Data` | int id |
| `S2C_Talent_Tree_Data` | int[] activated_ids |
| `S2C_Time_Gain_Data` | int last_gain_time; int accumulate_coin |
| `S2C_Treasure_Chest_Data` | int[] chest_ids; int[] buy_count |
| `S2C_UpdateHeroData` | PlayerDataHeros data |
| `S2C_Update_Achievement_Data` | AchievementReward[] box_rewards; int box_level; int box_points; int purchase; int box_reward_level; int box_extra_reward_level; int[] achieve_tab; int[] achieve_level; int[] achieve_value |
| `S2C_Update_Fight_Data_Succeed` |  |
| `S2C_Update_Guide` | int[] ids; int[] extra; int game_time; int skill_refresh; int kill_mon; int kill_boss; int[] kill_region_boss_count; long all_score; int rank_record; string name; long pid; int[] hero_id; int[] hero_star; int[] hero_lv; int lv; int exp; int[] equip_id; int[] equip_quality; int[] equip_lv; int gift_id; double gift_end_time; int cumulative_login_days; int last_login_day |
| `S2C_Update_Json` | string errMsg; int state |
| `S2C_Update_Server_Time` | long timestamp; long hp_next_recover |
