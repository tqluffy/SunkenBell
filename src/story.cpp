#include "story.hpp"

namespace tide {
// Each of these objects can be inspected again in the diver's logbook.
const Line Memories[MemoryCount] = {
    {Text{L"蓝边船票", L"Blue Ticket"},
     Text{L"儿童票撕成两半。背面有小穗的铅笔字。", L"Half a child's ferry ticket. Sui wrote on the back."},
     Text{L"「姐姐拿一半。我拿一半。这样谁也丢不了。」",
          L"\"Half for you, half for me. Now we can't get lost.\""}},
    {Text{L"病历卡", L"Patient Chart"},
     Text{L"乔穗，九岁。发热后失声，已满两年。", L"Qiao Sui, age nine. No voice since a fever two years ago."},
     Text{L"护士在角落画了一双小手，掌心碰着掌心。", L"In one corner a nurse drew two hands, palm to palm."}},
    {Text{L"空糖罐", L"Candy Tin"},
     Text{L"我把糖罐拴在她床头，好让她夜里能叫我。", L"I tied the tin to her bed so she could wake me at night."},
     Text{L"后来我去上夜班，她就敲给自己听。", L"When I took the night shift, she tapped it for herself."}},
    {Text{L"半张合照", L"Half a Photo"},
     Text{L"照相馆门口，两个小孩把耳朵贴在水管上。", L"Two kids outside a photo shop, ears pressed to a pipe."},
     Text{L"裁掉的那一边，我一直放在潜水衣里。", L"I've always kept the other half inside my diving suit."}},
    {Text{L"值班表", L"Duty Roster"},
     Text{L"暴雨那晚，老乔替人守闸。", L"Dad covered the floodgate shift the night of the storm."},
     Text{L"末班船开走以后，他还在朝岸上打手电。",
          L"Long after the last ferry left, he kept flashing his torch."}},
    {Text{L"蜡筒", L"Wax Cylinder"},
     Text{L"「给找不到家属的人留个口信吧。」", L"\"Leave a message for anyone who can't find their family.\""},
     Text{L"全镇最后一夜的声音，绕了这只筒一千圈。",
          L"Wuting's last night winds a thousand times around this wax."}},
    {Text{L"电工手套", L"Burnt Glove"},
     Text{L"掌心烧穿了。爹拔掉总机的插头以后，", L"A hole through the palm. Dad unplugged the switchboard."},
     Text{L"广播还在用娘的嗓音劝他把闸门打开。",
          L"Mum's voice still came through, begging him to open the gate."}},
    {Text{L"节目单", L"Playbill"},
     Text{L"小穗演一棵树。有个大人问她怎么不唱。", L"Sui played a tree. A grown-up asked why she didn't sing."},
     Text{L"她在纸上写，树当然不唱，是风在唱。", L"She wrote, \"Trees don't sing. The wind does.\""}},
    {Text{L"两枚顶针", L"Two Thimbles"},
     Text{L"一只给我，一只给她，套在指头上敲管子。", L"One each. We put them on to tap the pipes."},
     Text{L"一下是「等我」，两下是「一起回家」。",
          L"One tap meant \"Wait for me.\" Two meant \"Let's go home.\""}},
    {Text{L"作业簿", L"Exercise Book"},
     Text{L"题目是《我的家》。她没有写字。", L"The assignment was My Home. She didn't write a word."},
     Text{L"她画了一扇门，门边上画着两个一模一样的圆。",
          L"She drew a door with two identical circles beside it."}},
    {Text{L"断掉的背带", L"Torn Strap"},
     Text{L"那天她把我推进最后一扇车门。", L"She pushed me through the last door on the train."},
     Text{L"我握着她的书包带。车开了，手里只剩这一截。",
          L"I held on to her bag. The train left. I had only this strap."}},
    {Text{L"铁锈里的字", L"Rusty Letters"},
     Text{L"铜壁背面，刻着一个歪歪扭扭的「乔禾」。", L"Someone scratched \"Qiao He\" into the back of the bell."},
     Text{L"这么多年，原来她也在找我。", L"All these years, she'd been looking for me too."}}};
const Line Notes[17] = {
    {Text{L"漂流瓶", L"Bottled Note"},
     Text{L"雾汀的钟从来不报时。每当有人在海里走失，", L"Our bells never told time. If you lost someone at sea,"},
     Text{L"家里人就来摇一下。听见回声，才好办丧事。", L"you rang once. Only an echo let you hold a funeral."}},
    {Text{L"潜水札记", L"Diver's Notes"},
     Text{L"敲响手铃，水雾中就会现出旧时的路。", L"Ring your handbell to bring old paths out of the mist."},
     Text{L"路会消散。再敲一次，能让它多留一会儿。",
          L"Ring again before they fade to keep them a little longer."}},
    {Text{L"值班墙报", L"Notice Board"},
     Text{L"西边修枝人有一双冲刺靴。东边潜具库有气囊。",
          L"Tide Boots in the west. Air Bladder in the east Gear Locker."},
     Text{L"两件都拿到，就能从检票口往东进入无声街市。",
          L"With both, go east from the Ticket Gate to Silent Market."}},
    {Text{L"温室告示", L"Garden Notice"},
     Text{L"刺藤会扎破潜水衣。水底也没有路。", L"Thorns can tear your suit. There's no path underwater."},
     Text{L"如果铃响以后看见一道红线，马上离开原地。", L"If a red line appears after you ring, move at once."}},
    {Text{L"修枝人的粉笔字", L"Chalk Marks"},
     Text{L"靠近亮着的铜铃桩，敲一下手铃。", L"Ring your handbell beside the glowing brass post."},
     Text{L"跟着亮光走，全部唤醒才会开门。", L"Follow the light. Wake every post to open the door."}},
    {Text{L"油布上的脚印", L"Prints on Oilcloth"},
     Text{L"跳到最高处时横向冲刺，能越过整段断梁。", L"Dash at the top of your jump to cross the broken span."},
     Text{L"在空中只能冲一次。双脚落地，就能再冲。", L"You can dash once in the air. Land to dash again."}},
    {Text{L"儿科床头牌", L"Bedside Card"},
     Text{L"三号床，乔穗。最喜欢的东西是姐姐的手铃。", L"Bed 3. Qiao Sui. Loves her big sister's handbell."},
     Text{L"出院前她把铃铛留给了隔壁床的小男孩。",
          L"She left it for the boy in the next bed when she went home."}},
    {Text{L"维修工单", L"Work Order"},
     Text{L"白汽冒出之前，管口会先亮起来。", L"The vents glow red before the steam comes out."},
     Text{L"趁红光熄灭通过，或等它喷完再走。", L"Cross when the glow fades or wait for the jet to stop."}},
    {Text{L"试压记录", L"Pressure Test"},
     Text{L"下落时再跳一次，气囊会把人托上去。", L"Jump again as you fall. The bladder will lift you."},
     Text{L"踩稳再出发。往上走，才是那口钟的位置。", L"Find your footing first. The bell is up above."}},
    {Text{L"广播稿", L"Radio Script"},
     Text{L"请勿回答来自水面的呼救。", L"Do not answer cries for help from the surface."},
     Text{L"如呼救者直呼您的姓名，立即切断通话。", L"If the caller uses your name, hang up immediately."}},
    {Text{L"石灰墙", L"Whitewashed Wall"},
     Text{L"「阿禾，我把你娘唱的歌忘了。", L"\"A-He, I can't remember the song your mother used to sing."},
     Text{L"现在有东西天天在我窗外唱给我听。」", L"Now something sings it outside my window every night.\""}},
    {Text{L"旧潜水图", L"Old Dive Map"},
     Text{L"竖井下的钟表铺还有电话。", L"There's a phone at the Clock Shop below the shaft."},
     Text{L"往西是终点站。往东的戏院里，曾经住过一对姐妹。",
          L"West, Terminus. East, the theatre where two sisters lived."}},
    {Text{L"停摆的钟", L"Stopped Clock"},
     Text{L"所有指针都停在三点十七分。", L"Every clock here stopped at 3:17."},
     Text{L"小穗打来电话的时候，我床头的闹钟也是这个点。", L"So did the clock by my bed the night Sui called."}},
    {Text{L"认领簿", L"Claims Ledger"},
     Text{L"第十二行，登记者乔穗，失物为「我姐姐」。",
          L"Entry 12. Reported by Qiao Sui. Missing item, \"My sister.\""},
     Text{L"认领日期一栏里有两个很小的手指印。", L"Two tiny fingerprints where the claim date should be."}},
    {Text{L"司铃人的交代", L"Bell Keeper's Note"},
     Text{L"把东西两座配重放下来，再上钟腹。", L"Lower both weights before you climb inside the bell."},
     Text{L"天线上可以接通广播，也可以剪断海缆。自己选。",
          L"At the antenna, go on air or cut the cable. Your choice."}},
    {Text{L"投递须知", L"Delivery Rules"},
     Text{L"站在金色踏板上敲铃，把自己的残影留在那里。", L"Ring on the gold plate to leave an echo of yourself."},
     Text{L"趁回声没有散去，踩上青色踏板。中途别再敲铃。",
          L"Reach the blue plate before it fades. Don't ring again."}},
    {Text{L"投递簿   /   九月十七日", L"Mail Log   /   September 17"},
     Text{L"死信一封。收件人，乔禾。寄件人，乔建川。", L"Undelivered. From Qiao Jianchuan to Qiao He."},
     Text{L"红蓝两枚邮戳不全，暂存地下室。值夜班的字迹是爹的。",
          L"Held below for two missing stamps. I know Dad's handwriting."}}};
const Text EndingNames[] = {Text{L"借来的声音", L"Borrowed Voice"}, Text{L"长夜值守", L"Night Watch"},
                            Text{L"两声，回家", L"Two Taps Home"}, Text{L"死信邮局", L"Dead Letter Office"}};
const Text ItemNames[] = {Text{L"沿线电话", L"Use phone"},
                          Text{L"取走潮行靴", L"Take Tide Boots"},
                          Text{L"取走浮鳔", L"Take Air Bladder"},
                          Text{L"唤醒大钟", L"Wake the bell"},
                          Text{L"拾取遗物", L"Take relic"},
                          Text{L"松开配重", L"Drop weight"},
                          Text{L"查看", L"Inspect"},
                          Text{L"剪断海缆", L"Cut the cable"},
                          Text{L"接通广播", L"Go on air"},
                          Text{L"触摸铃架", L"Touch the bell"},
                          Text{L"取回邮戳", L"Take stamp"},
                          Text{L"拆开来信", L"Open letter"}};
const Text StoryTitles[] = {Text{L"来自海床的电话", L"A Call from Below"}, Text{L"温室的钟", L"The Garden Bell"},
                            Text{L"机房的钟", L"The Works Bell"}, Text{L"街市的钟", L"The Market Bell"},
                            Text{L"到达天线", L"At the Antenna"}};

Script newGameStory() {
    Script s;
    s.add(Text{L"乔禾   /   潜水记录", L"Qiao He   /   Dive Log"},
          Text{L"雾汀沉进海里十七年了。昨天凌晨三点十七分，",
               L"Wuting sank seventeen years ago. At 3:17 yesterday morning,"},
          Text{L"我接到一通电话。来电号码是我小时候的家。",
               L"my phone rang. I recognised our old number."});
    s.add(Text{L"电话里的孩子", L"A Child on the Line"},
          Text{L"「姐，最后一班船是不是快开了？」", L"\"Sis, is the last ferry leaving soon?\""},
          Text{L"「你把三口钟都敲响，我就知道往哪儿游了。」",
               L"\"Ring all three bells so I'll know which way to swim.\""});
    s.add(Text{L"乔禾", L"Qiao He"},
          Text{L"报失踪那年，小穗九岁。", L"My little sister Sui was nine when she went missing."},
          Text{L"我带上爹的手铃，把潜水绳系在了老渡口。",
               L"I took Dad's handbell and tied my dive line to the old pier."});
    return s;
}
Script postStory(int stage) {
    Script s;
    if (stage == 0) {
        s.add(Text{L"夜间投递", L"Night Mail"},
              Text{L"天线背面多了一根线。电话里，传来盖章的声音。",
                   L"A new wire behind the antenna. The thud of a rubber stamp."},
              Text{L"有人读出了我的名字。是那个教我写字的人。",
                   L"Someone read my name aloud. The man who taught me to write."});
        s.add(Text{L"值班员", L"Night Clerk"},
              Text{L"「乔禾，有你一封信。搁了十七年。」",
                   L"\"Qiao He, there's a letter for you. Seventeen years late.\""},
              Text{L"「东西两边的档案室各收着一枚邮戳。带到地下室来。」",
                   L"\"Bring the stamps from both archives down to the basement.\""});
        s.add(Text{L"投递须知", L"Delivery Rules"},
              Text{L"站在金色踏板上敲铃，留下残影。", L"Ring on gold. Leave your echo standing there."},
              Text{L"回声消散前，自己站上青色踏板。途中不要再敲。",
                   L"Get to the blue plate before it fades. Don't ring again."});
    } else if (stage == 1) {
        s.add(Text{L"红墨邮戳", L"Red Stamp"},
              Text{L"印章上刻着半座小小的屋子。爹的字。", L"Half a little house on the stamp. Dad's handiwork."},
              Text{L"他从前替人写信，写完总要画上这么一座小屋。",
                   L"He drew one at the end of every letter he wrote for people."});
    } else {
        s.add(Text{L"蓝墨邮戳", L"Blue Stamp"},
              Text{L"另外半座屋子，旁边有两个小点。", L"The other half of the house. Two dots at the door."},
              Text{L"那是我和小穗掉下的两颗门牙。爹说这样才认得路。",
                   L"Two baby teeth, mine and Sui's. Dad said they'd guide us home."});
    }
    return s;
}
Script foundStory(Object type, int id, int count) {
    Script s;
    switch (type) {
    case Object::Boot:
        s.add(Text{L"潮行靴   /   已装配", L"Tide Boots   /   Equipped"},
              Text{L"靴底的水泵还能用。按冲刺键，向面朝的方向冲出。",
                   L"The pumps still work. Press Dash to burst forward."},
              Text{L"空中也能用一次。冲刺时可以穿过危险。",
                   L"Dash once in midair. You can pass through danger as you dash."});
        break;
    case Object::Lung:
        s.add(Text{L"浮鳔   /   已装配", L"Air Bladder   /   Equipped"},
              Text{L"旧气囊里还留着一口干净的空气。", L"One last breath of clean air inside this old bladder."},
              Text{L"在空中再按一次跳跃，就能再向上跳。", L"Press Jump again in midair to rise higher."});
        break;
    case Object::Bell:
        if (id == West) {
            s.add(Text{L"第一病房   /   留声", L"Ward One   /   Recording"},
                  Text{L"「乔禾，妹妹的药带上了没有？」", L"\"Qiao He, did you bring your sister's medicine?\""},
                  Text{L"我听见娘在叫我。她死在雾汀沉没的前一年。",
                       L"Mum's voice. She died the year before Wuting sank."});
            s.add(Text{L"乔禾", L"Qiao He"},
                  Text{L"她每个字都说得很像。只有最后那声咳嗽，",
                       L"Every word sounded just like her. Then came that cough."},
                  Text{L"一模一样地响了三次。", L"The exact same cough. Three times."});
        } else if (id == East) {
            s.add(Text{L"广播室   /   留声", L"Radio Room   /   Recording"},
                  Text{L"「阿禾，别答应它。它学得会人说话。」",
                       L"\"A-He, don't answer it. It can learn our voices.\""},
                  Text{L"是爹。他的声音从一排没有接线的喇叭里传来。",
                       L"Dad. Speaking through a row of disconnected speakers."});
            s.add(Text{L"广播室   /   留声", L"Radio Room   /   Recording"},
                  Text{L"「我把它锁在镇上了。千万别让它沿着电话线……」",
                       L"\"I've locked it in the town. Don't let it up the phone line...\""},
                  Text{L"后面是一阵水声。然后，有人在轻轻试我的名字。",
                       L"Water. Then something softly trying out my name."});
        } else {
            s.add(
                Text{L"终点站   /   留声", L"Terminus   /   Recording"},
                Text{L"广播里全是哭声。忽然有个孩子开口了。", L"Sobbing filled the speakers. Then a child spoke."},
                Text{L"「姐姐，你怎么还不来接我呀？」", L"\"Sis, why haven't you come to get me yet?\""});
            s.add(
                Text{L"乔禾", L"Qiao He"},
                Text{L"我终于想起来那通电话哪里不对了。", L"At last I knew what was wrong with that phone call."},
                Text{L"小穗生过一场高烧。镇子沉没时，她已经不会说话了。",
                     L"Sui lost her voice to a fever long before the town sank."});
        }
        if (count == 3)
            s.add(Text{L"中央总机", L"Switchboard"},
                  Text{L"三口钟的声音在头顶汇到了一起。", L"The three bells sound as one overhead."},
                  Text{L"中央总机上方，通向逆潮钟楼的门开了。",
                       L"Above the Switchboard, the door to Tide Tower opens."});
        else
            s.add(
                Text{L"铜铃余响", L"After the Bell"},
                Text{L"一缕声音沿着管道流回中央总机。", L"One last note runs down the pipes to the Switchboard."},
                Text{L"电话能送我回到去过的电话亭。", L"A phone can take me back to any booth I've found."});
        break;
    case Object::Lever:
        s.add(Text{L"配重落下", L"Weight Released"},
              count == 2 ? Text{L"最后一条铁链也沉入水中。", L"The last chain sinks beneath the water."}
                         : Text{L"第一条铁链沉入水中。", L"The first chain sinks beneath the water."},
              count == 2
                  ? Text{L"司铃台上方传来一声深长的吸气。", L"A long, deep breath from above the Bell Deck."}
                  : Text{L"司铃台另一头还有一座配重。", L"There's one more weight across the Bell Deck."});
        break;
    case Object::Memory:
        s.pages[s.count++] = Memories[id];
        if (count % 4 == 0)
            s.add(Text{L"遗物   /   心跳", L"Relic   /   Heartbeat"},
                  Text{L"有一小段回忆回到了该在的地方。", L"A piece of my past slips back into place."},
                  count == 12
                      ? Text{L"体力上限提升。去天线的铃架前，敲出回家的暗号。",
                             L"One more heart. Ring our secret signal at the antenna."}
                      : Text{L"体力上限提升，潜水衣已修复。", L"One more heart. Your suit is as good as new."});
        break;
    case Object::Stamp:
        s = postStory(id == RedStamp ? 1 : 2);
        if (count == 2)
            s.add(Text{L"地下室", L"Basement"},
                  Text{L"两枚邮戳拼在一起，成了一间完整的房子。", L"The two stamps fit together. A whole house."},
                  Text{L"档案室之间的门打开了。里面有东西在翻动信纸。",
                       L"The door between the archives opens. Paper rustles inside."});
        break;
    case Object::Note:
        s.pages[s.count++] = Notes[id];
        break;
    case Object::Home:
        if (count < 12)
            s.add(Text{L"一对凹痕", L"Two Dents"},
                  Text{L"铜铃上有两道很小的凹痕，像是什么人留下的记号。",
                       L"Two tiny dents in the brass. Someone left a mark."},
                  Text{L"记忆还不完整。找齐十二件遗物，也许我就能想起来。",
                       L"Maybe I'll remember when I find all twelve relics."});
        else
            s.add(Text{L"一对凹痕", L"Two Dents"},
                  Text{L"一下是「等我」。两下是「一起回家」。",
                       L"One tap for \"Wait for me.\" Two for \"Let's go home.\""},
                  Text{L"站在这里，等手铃冷却就再敲一次。",
                       L"Ring here. As soon as your bell is ready, ring again."});
        break;
    default:
        break;
    }
    return s;
}
Script arenaStory(int boss, bool won) {
    Script s;
    if (won) {
        if (boss == 1)
            s.add(Text{L"缝嘴花母", L"Stitchmouth"},
                  Text{L"花苞全开了。每一朵里头，都有一颗乳牙。",
                       L"All the buds open. A baby tooth inside each one."},
                  Text{L"藤蔓松开了东边病房的门。", L"The vines let go of the ward door to the east."});
        if (boss == 2)
            s.add(Text{L"喘息炉心", L"Furnace Heart"},
                  Text{L"炉膛咳出一把铜钥匙。", L"The furnace coughs up a brass key."},
                  Text{L"钥匙上拴着的电线，一直伸向西边的广播室。",
                       L"A wire tied to it runs west to the Radio Room."});
        if (boss == 3)
            s.add(Text{L"白灯游列", L"Pale Express"},
                  Text{L"白光从身边擦过去。玻璃后面全是空座位。",
                       L"A flash of white. Every seat behind the glass is empty."},
                  Text{L"东边的失物招领处亮起了一盏灯。", L"A light comes on in Lost and Found to the east."});
        if (boss == 5)
            s.add(Text{L"复写员", L"The Copyist"},
                  Text{L"它摊开两手，露出一对蓝色的邮戳。", L"It opens its hands. A blue postmark on each palm."},
                  Text{L"所有没能寄出的信，像雪片一样落下来。",
                       L"All the letters that never made it home fall like snow."});
        if (boss == 4)
            s.add(Text{L"万口之钟", L"Bell of Mouths"},
                  Text{L"无数个声音终于松开了我的喉咙。", L"A thousand voices let go of my throat."},
                  Text{L"最后一个消失的，是我自己的。右侧升降机通向天线。",
                       L"Mine is the last to fade. The right lift goes to the antenna."});
    } else {
        if (boss == 1)
            s.add(Text{L"缝嘴花母", L"Stitchmouth"},
                  Text{L"花根在我脚下游动。它在等我站定。",
                       L"Roots move under my feet. Waiting for me to stand still."},
                  Text{L"避开红色预兆，靠近发亮的铃桩敲铃，跟着光走。",
                       L"Dodge the red marks. Follow the light and ring at each post."});
        if (boss == 2)
            s.add(Text{L"喘息炉心", L"Furnace Heart"},
                  Text{L"炉膛开始吸气。铁板上浮出一道红光。",
                       L"The furnace draws breath. A red line creeps across the iron."},
                  Text{L"跳过热浪。靠近亮起的铃桩，用手铃让炉子哑火。",
                       L"Jump the heat wave. Ring at each lit post to drown the fire."});
        if (boss == 3)
            s.add(Text{L"白灯游列", L"Pale Express"},
                  Text{L"车灯从水里照过来。我看见车头有两排牙齿。",
                       L"Headlights under the water. Two rows of teeth up front."},
                  Text{L"别站在灯光的轨迹上。追着发亮的铃桩敲铃。",
                       L"Stay out of the beam. Ring beside each glowing post."});
        if (boss == 5)
            s.add(Text{L"复写员", L"The Copyist"},
                  Text{L"「两枚邮戳，两个人。哪一个才是真的乔禾？」",
                       L"\"Two stamps. Two people. Which of you is Qiao He?\""},
                  Text{L"完成三对踏板。避开追着你走的纸人，别碰它。",
                       L"Match three pairs of plates. Keep away from the paper doll."});
        if (boss == 4)
            s.add(Text{L"万口之钟", L"Bell of Mouths"},
                  Text{L"「姐姐，你怎么也学会不说话了？」", L"\"Sis, when did you learn to be so quiet?\""},
                  Text{L"钟声会从三个方向逼近。敲响发亮的铃桩，直到它安静。",
                       L"Watch for attacks from three sides. Ring at each lit post."});
    }
    return s;
}
Script recalledStory(int id) {
    if (id == 0)
        return newGameStory();
    if (id == 4) {
        Script s;
        s.add(Text{L"潮汐天线", L"Antenna"},
              Text{L"左边是海缆，右边是广播。姐姐的声音从两边传来。",
                   L"Cable on the left. Radio on the right. My voice from both."},
              Text{L"在天线正中，挂着一只小得出奇的铃。", L"A tiny bell hangs in the middle of the antenna."});
        return s;
    }
    auto s = foundStory(Object::Bell, id == 1 ? West : id == 2 ? East : Abyss, 1);
    s.count = 2;
    return s;
}
Script finishStory(int which) {
    Script s;
    if (which == 3) {
        s.add(
            Text{L"乔建川   /   致乔禾", L"Qiao Jianchuan   /   To my daughter"},
            Text{L"「阿禾，车门关上的时候，你没松手。", L"\"A-He, when the train doors shut, you didn't let go."},
            Text{L"是我拿修网的刀，割断了你妹妹的书包带。」",
                 L"I cut your sister's schoolbag strap with my net knife.\""});
        s.add(Text{L"信纸第二页", L"Page Two"},
              Text{L"「车再不开，一车人都走不了。", L"\"If the train stayed, everyone on board would die."},
              Text{L"你们两个，一个怪自己没抓稳，一个怪自己没上车。」",
                   L"You wished you'd held on tighter. She wished she'd got on.\""});
        s.add(Text{L"信纸第三页", L"Page Three"},
              Text{L"「我不晓得这封信能寄到哪里。", L"\"I don't know where this letter will end up."},
              Text{L"你要是见到妹妹，替我告诉她，爹没怪过她。」",
                   L"If you see your sister, tell her Dad never blamed her.\""});
        s.add(Text{L"落款下面", L"Below the Signature"},
              Text{L"有一座画歪的小屋。两个点旁边，添了第三个点。",
                   L"A crooked little house. A third dot beside the first two."},
              Text{L"我找了支铅笔，替他把烟囱里那一缕烟补上了。",
                   L"I found a pencil and drew a wisp of smoke over the chimney."});
    } else if (which == 0) {
        s.add(Text{L"接通", L"On Air"},
              Text{L"「雾汀最后一班渡船，就要开了。」", L"\"Last call for the ferry out of Wuting.\""},
              Text{L"我把话筒递给她。有人从另一边紧紧握住我的手。",
                   L"I hand her the receiver. A hand closes tight around mine."});
        s.add(Text{L"次日清晨", L"The Next Morning"},
              Text{L"救援船只捞到一件空潜水衣。", L"The rescue boat brought up an empty diving suit."},
              Text{L"沿海的每一部电话，都在凌晨三点十七分响过一次。",
                   L"At 3:17 a.m. every phone along the coast rang once."});
        s.add(Text{L"未接来电   /   乔禾", L"Missed Call   /   Qiao He"},
              Text{L"「我回来了。能不能，帮我开一下门？」", L"\"I'm home. Could you open the door for me?\""});
    } else if (which == 1) {
        s.add(Text{L"断缆", L"Line Cut"},
              Text{L"我剪断海缆。海面上，最后一盏红灯熄灭了。",
                   L"I cut the cable. The last red light on the water goes out."},
              Text{L"我留在总机旁，听着它试遍我认识的每一个人的声音。",
                   L"I stay by the switchboard. It tries every voice I know."});
        s.add(Text{L"第六百二十七夜", L"Night 627"},
              Text{L"今天它没说话。它在门外敲了一下。", L"Today it didn't speak. One knock on the door."},
              Text{L"隔了好久，又敲了一下。", L"A long time later, another."});
        s.add(Text{L"乔禾", L"Qiao He"}, Text{L"我把手放在门上。", L"I rest my hand against the door."},
              Text{L"明天，也许明天，我就能分辨出来了。", L"Tomorrow. Maybe tomorrow I'll know the difference."});
    } else {
        s.add(Text{L"回音", L"Echo"},
              Text{L"我敲了两下。水管里，很轻很轻地，也回了两下。",
                   L"I tap twice. Two faint taps come back through the pipes."},
              Text{L"没有人叫我的名字。那不是它学得会的声音。",
                   L"Nobody says my name. That's a sound it could never learn."});
        s.add(Text{L"乔禾", L"Qiao He"}, Text{L"「小穗，我们回家。」", L"\"Sui, let's go home.\""},
              Text{L"成千上万张嘴终于各自吐出了一个名字。",
                   L"Thousands of mouths open. From each, a different name."});
        s.add(Text{L"清晨五时零九分", L"5:09 a.m."},
              Text{L"天亮的时候，我把两半张船票放在一起。",
                   L"At first light, I put the two halves of the ticket together."},
              Text{L"船夫把票撕了，往身后招招手，给我们留了两个座。",
                   L"The ferryman tears it and waves us in. Two seats are waiting."});
    }
    return s;
}
Text objective(uint32_t f, int room) {
    if (room >= MainRooms) {
        if (f & Letter)
            return Text{L"旧信已经送达，电话仍可通往小镇", L"Letter delivered. Take a phone back to town."};
        if (room == 44)
            return Text{L"用两枚邮戳领取父亲的信", L"Use both stamps to claim Dad's letter."};
        if ((f & Stamps) == Stamps)
            return Text{L"从红墨或蓝墨档案室前往无人签收处", L"Go to Unclaimed from either archive."};
        if (f & RedStamp)
            return Text{L"前往邮局东侧的蓝墨档案室", L"Visit the Blue Archive east of Night Mail."};
        if (f & BlueStamp)
            return Text{L"前往邮局西侧的红墨档案室", L"Visit the Red Archive west of Night Mail."};
        return Text{L"分别取回邮局东西两侧的邮戳", L"Find the stamps east and west of Night Mail."};
    }
    if (room == 39)
        return Text{L"决定雾汀最后一次广播的内容", L"Choose Wuting's final broadcast."};
    if (room == 38)
        return Text{L"顺着亮光敲响铃桩，登上天线", L"Ring at the lit posts. Climb to the antenna."};
    if ((f & Fuses) == Fuses)
        return Text{L"从司铃台上方进入钟腹", L"Enter the bell above the Bell Deck."};
    if ((f & Bells) == Bells) {
        if (room == 35 || room == 36 || room == 37) {
            if (f & FuseL)
                return Text{L"去司铃台东侧放下高音配重", L"Drop the weight east of the Bell Deck."};
            if (f & FuseR)
                return Text{L"去司铃台西侧放下低音配重", L"Drop the weight west of the Bell Deck."};
            return Text{L"解开司铃台两侧的配重", L"Drop both weights beside the Bell Deck."};
        }
        return Text{L"返回中央总机，上行至逆潮钟楼", L"Return to the Switchboard. Go up to Tide Tower."};
    }
    if ((room >= 3 && room <= 12) && !(f & West))
        return (f & Boot) ? Text{L"从断梁上行，往东寻找温室的钟", L"Go up at Broken Span. Head east for the bell."}
                          : Text{L"向西，去修枝人小屋找潮行靴", L"Go west to the Pruner's Hut for Tide Boots."};
    if ((room >= 13 && room <= 22) && !(f & East))
        return (f & Lung) ? Text{L"从烟囱上行，往西寻找机房的钟", L"Go up at the flue. Head west for the bell."}
                          : Text{L"向东，去潜具库找浮鳔", L"Go east to the Gear Locker for the Air Bladder."};
    if (room <= 1 && (f & Tools) != Tools)
        return Text{L"穿过检票口，乘升降机去中央总机", L"Take the lift at the Ticket Gate to the Switchboard."};
    if (room >= 24 && room <= 33 && room != 25 && !(f & Abyss))
        return Text{L"从钟表铺向西，去终点站下方寻找第三口钟",
                    L"Go west from the Clock Shop. Search below Terminus."};
    if (!(f & West) && !(f & East))
        return Text{L"西去温室，东去机房，任选一条路", L"Choose west for the garden or east for the works."};
    if (!(f & West))
        return Text{L"前往中央总机西边的倒生温室", L"Go west from the Switchboard to the garden."};
    if (!(f & East))
        return Text{L"前往中央总机东边的余烬机房", L"Go east from the Switchboard to the works."};
    return Text{L"从中央总机下行，穿过检票口东门", L"Go down to the Ticket Gate. Take the east exit."};
}
Text requirement(uint32_t need, uint32_t have) {
    uint32_t v = need & ~have;
    if (v & Post)
        return Text{L"通关之后，沿线电话会多出一座邮局", L"Finish the story to reach the post office by phone."};
    if (v & Stamps)
        return Text{L"需要红墨、蓝墨两枚邮戳", L"You need both the red and blue stamps."};
    if (v & Solved)
        return Text{L"先依次敲响发光的铃桩", L"Ring beside the glowing posts in order."};
    if (v & Defeated)
        return Text{L"先让这里的守卫安静", L"Silence the guardian first."};
    if (need == Bells)
        return Text{L"唤醒温室、机房和街市的三口钟", L"Wake the bells in the garden, works and market."};
    if (need == Fuses)
        return Text{L"先放下司铃台两边的配重", L"Drop both weights beside the Bell Deck first."};
    if (need == Tools && v == Tools)
        return Text{L"需要潮行靴和浮鳔", L"You need the Tide Boots and Air Bladder."};
    if (v & Boot)
        return Text{L"需要温室里的潮行靴", L"Find the Tide Boots in the garden."};
    if (v & Lung)
        return Text{L"需要机房里的浮鳔", L"Find the Air Bladder in the works."};
    if (v & West)
        return Text{L"先唤醒温室的钟", L"Wake the garden bell first."};
    if (v & East)
        return Text{L"先唤醒机房的钟", L"Wake the bell in the works first."};
    if (v & Abyss)
        return Text{L"先唤醒街市的钟", L"Wake the market bell first."};
    return Text{L"门还没有开", L"The door is still shut."};
}
} // namespace tide
