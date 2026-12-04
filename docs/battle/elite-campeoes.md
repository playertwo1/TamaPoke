# Elite dos Quatro e campeões (Fase 7.13)

GERADO por `python tools/gen_gyms.py` (regras em `tools/gym_plans.py`, função `monta_liga`) — não editar; para vetar
um time, diga qual e por quê e a regra do gerador muda (ou entra uma exceção curada). São 45 times (9 regiões × (4 da
Elite + 1 campeão)), 135 Pokémon. Os dados vão pela mesma tabela dos ginásios (`gyms_plans.h`, `RIVAL_PLANS`).

## Regras (todas determinísticas, sem aleatoriedade)

1. **Assinatura (★)**: um golpe fixo por Pokémon que ele aprende até o nível de referência do líder. Atacante: o melhor
   golpe do tema (ou do próprio tipo). Parede e suporte: o golpe de status do tema (a 1ª opção que aprende). Sem
   repetir o golpe nem o efeito de status em dois membros do mesmo treinador. O asterisco marca um golpe da
   lista curada da Liga, usada quando a espécie tem menos de quatro golpes válidos na lista de aprendizado.
   Os golpes aprendidos por nível podem ser substituídos pelo conjunto automático em níveis mais baixos.
2. **Item**: atacante frágil → Faixa Focal; senão a Placa do tipo da assinatura (Fogo/Água/Planta/Elétrico) ou Faixa
   de Poder. Parede → Sobras (HP base ≥ 90) ou o Colete da defesa mais fraca (a simulação mostrou que Sobras rende
   mais que Colete numa parede de muito HP, então o "item mais forte" do campeão é o medido, não o suposto).
   Suporte → Faixa Focal se frágil, senão Sobras.
3. **Baga**: a de resistência (Fogo/Água/Planta) ao tipo que mais ameaça o membro (fraqueza ×2 ou mais); sem
   fraqueza a eles: parede = Cura, suporte = Antiestado, atacante = nenhuma — exceto o **ás** do time (maior soma de
   stats base) e todos os atacantes do **campeão**, que levam Baga de Cura (ajuste de equilíbrio da Copa, ver
   `docs/battle/ELITE-7-13.md`).
4. **Passiva**: atacante = Moxie (frágil: Potência antes); parede = Armadura, Regeneração; suporte = Intimidar,
   Regeneração; assinatura de clima (suporte/parede) = Invocador; sem Robustez se leva Faixa Focal. "da espécie" = a
   passiva que a espécie já tem.
5. **Posição**: o 3º do time fica atrás (recebe metade do dano físico). Escolhido por: suporte > frágil > parede >
   atacante; a igual classe, o de menor Defesa base. Os outros dois mantêm a ordem original (o mais forte por último
   da frente).
6. **Plano**: uma frase com o arquétipo (ofensiva ≥2 atacantes; muralha ≥2 paredes; de controle se há suporte e ≤1
   atacante; equilibrada), quem abre com que assinatura e quem fica atrás.

## Kanto

### Lorelei — Elite 1 (Gelo)

**Plano:** De controle de Gelo: Dewgong (Raio Aurora, Sobras) e Jynx (Pancada, Faixa de Poder) abrem; Cloyster fica atrás (prepara o campo) com Presa de Gelo e Sobras e Baga de Planta.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Dewgong (#87) | parede | ★ Raio Aurora, Cabecada, Raio de Gelo, Revolver d'Agua \* | Armadura | Sobras | Baga de Planta |
| frente 2 | Jynx (#124) | atacante | ★ Pancada, Pancada Corporal, Confusao \*, Caco de Gelo \* | nenhuma | Faixa de Poder | Baga de Fogo |
| atrás | Cloyster (#91) | suporte | ★ Presa de Gelo, Revolver d'Agua, Raio Aurora, Caco de Gelo \* | nenhuma | Sobras | Baga de Planta |

### Bruno — Elite 2 (Lutador)

**Plano:** Ofensiva de Lutador: Hitmonchan (Esfera de Aura, Faixa de Poder) e Machamp (Quebra-Tijolo, Faixa de Poder) abrem; Onix fica atrás (parede, recebe metade do dano físico) com Guincho e Colete Especial e Baga de Água.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Hitmonchan (#107) | atacante | ★ Esfera de Aura, Esmagar Rocha, Agilidade, Detectar \* | Potência | Faixa de Poder | sem baga |
| frente 2 | Machamp (#68) | atacante | ★ Quebra-Tijolo, Derrubar, Esmagar Rocha, Terraplanagem | Potência | Faixa de Poder | Baga de Cura |
| atrás | Onix (#95) | parede | Lancamento de Rocha, Sopro do Dragao, Investida, ★ Guincho | Robustez | Colete Especial | Baga de Água |

### Agatha — Elite 3 (Fantasma)

**Plano:** Ofensiva de Fantasma: Haunter (Bola Sombria, Faixa Focal) e Gengar (Garra Sombria, Faixa de Poder) abrem; Golbat fica atrás (prepara o campo) com Hipnose e Sobras e Baga Antiestado.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Haunter (#93) | atacante frágil | ★ Bola Sombria, Pulso Sombrio, Garra Sombria, Confusao | nenhuma | Faixa Focal | sem baga |
| frente 2 | Gengar (#94) | atacante | ★ Garra Sombria, Bola Sombria, Pulso Sombrio, Confusao | nenhuma | Faixa de Poder | Baga de Cura |
| atrás | Golbat (#42) | suporte | Ataque de Asa, Absorver, Mordida, ★ Hipnose | nenhuma | Sobras | Baga Antiestado |

### Lance — Elite 4 (Dragão)

**Plano:** Ofensiva de Dragão: Gyarados (Mastigada, Faixa de Poder) e Dragonite (Investida do Dragao, Faixa de Poder) abrem; Dragonair fica atrás (defesa baixa, recebe metade do dano físico) com Giro Brutal e Faixa de Poder.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Gyarados (#130) | atacante | ★ Mastigada, Cabeca de Ferro, Mordida, Investida | Moxie | Faixa de Poder | sem baga |
| frente 2 | Dragonite (#149) | atacante | ★ Investida do Dragao, Furacao, Corte de Ar, Giro Brutal | nenhuma | Faixa de Poder | Baga de Cura |
| atrás | Dragonair (#148) | atacante | ★ Giro Brutal, Investida do Dragao, Investida, Onda de Choque | nenhuma | Faixa de Poder | sem baga |

### Blue — Campeão (Misto)

**Plano:** Muralha de vários tipos: Umbreon (Derrubar, Sobras) e Arcanine (Explosao de Chamas, Placa de Fogo) abrem; Blastoise fica atrás (parede, recebe metade do dano físico) com Hidro Bomba e Colete Sólido e Baga de Planta.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Umbreon (#197) | parede | ★ Derrubar, Investida, Mordida, Pulso Sombrio | nenhuma | Sobras | Baga de Cura |
| frente 2 | Arcanine (#59) | atacante | ★ Explosao de Chamas, Brasa, Presa de Fogo \*, Mordida \* | Intimidar | Placa de Fogo | Baga de Água |
| atrás | Blastoise (#9) | parede | ★ Hidro Bomba, Canhao de Flash, Raio de Bolhas, Revolver d'Agua | Regeneração | Colete Sólido | Baga de Planta |

## Johto

### Will — Elite 1 (Psíquico)

**Plano:** Ofensiva de Psíquico: Jynx (Pancada Corporal, Faixa de Poder) e Xatu (Psiquico, Faixa de Poder) abrem; Slowbro fica atrás (prepara o campo) com Raio Psiquico e Sobras e Baga de Planta.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Jynx (#124) | atacante | ★ Pancada Corporal, Pancada, Confusao \*, Caco de Gelo \* | nenhuma | Faixa de Poder | Baga de Fogo |
| frente 2 | Xatu (#178) | atacante | ★ Psiquico, Corte de Ar, Bicada, Vento Favoravel | nenhuma | Faixa de Poder | sem baga |
| atrás | Slowbro (#80) | suporte | ★ Raio Psiquico, Psiquico, Pulso d'Agua, Cabecada Zen | Regeneração | Sobras | Baga de Planta |

### Koga — Elite 2 (Veneno)

**Plano:** De controle de Veneno: Venomoth (Raio Psiquico, Faixa de Poder) e Crobat (Hipnose, Sobras) abrem; Muk fica atrás (prepara o campo) com Golpe Envenenado e Sobras e Baga Antiestado.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Venomoth (#49) | atacante | ★ Raio Psiquico, Investida, Po Venenoso, Po Paralisante | nenhuma | Faixa de Poder | Baga de Fogo |
| frente 2 | Crobat (#169) | suporte | Ataque de Asa, Absorver, Corte de Ar, ★ Hipnose | nenhuma | Sobras | Baga Antiestado |
| atrás | Muk (#89) | suporte | ★ Golpe Envenenado, Pancada, Ferrao Venenoso, Guincho | Contágio | Sobras | Baga Antiestado |

### Bruno — Elite 3 (Lutador)

**Plano:** Ofensiva de Lutador: Hitmontop (Combate Corpo a Corpo, Faixa de Poder) e Machamp (Quebra-Tijolo, Faixa de Poder) abrem; Hitmonchan fica atrás (defesa baixa, recebe metade do dano físico) com Esfera de Aura e Faixa de Poder.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Hitmontop (#237) | atacante | ★ Combate Corpo a Corpo, Soco Surpresa, Investida, Agilidade | Potência | Faixa de Poder | sem baga |
| frente 2 | Machamp (#68) | atacante | ★ Quebra-Tijolo, Derrubar, Esmagar Rocha, Terraplanagem | Potência | Faixa de Poder | Baga de Cura |
| atrás | Hitmonchan (#107) | atacante | ★ Esfera de Aura, Esmagar Rocha, Agilidade, Detectar \* | Potência | Faixa de Poder | sem baga |

### Karen — Elite 4 (Sombrio)

**Plano:** Ofensiva de Sombrio: Umbreon (Guincho, Sobras) e Houndoom (Pulso Sombrio, Faixa de Poder) abrem; Murkrow fica atrás (frágil, recebe metade do dano físico) com Jogo Sujo e Faixa Focal.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Umbreon (#197) | parede | Derrubar, Investida, Mordida, ★ Guincho | nenhuma | Sobras | Baga de Cura |
| frente 2 | Houndoom (#229) | atacante | ★ Pulso Sombrio, Lanca-chamas, Mastigada, Presa de Fogo | nenhuma | Faixa de Poder | Baga de Água |
| atrás | Murkrow (#198) | atacante frágil | ★ Jogo Sujo, Ataque de Asa, Garantia, Bicada | nenhuma | Faixa Focal | sem baga |

### Lance — Campeão (Dragão)

**Plano:** Ofensiva de Dragão: Druddigon (Garra de Dragao, Faixa de Poder) e Dragonite (Investida do Dragao, Faixa de Poder) abrem; Gyarados fica atrás (defesa baixa, recebe metade do dano físico) com Hidro Bomba e Placa de Água e Baga de Cura.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Druddigon (#621) | atacante | ★ Garra de Dragao, Cabeca de Ferro, Mastigada, Talho | Potência | Faixa de Poder | Baga de Cura |
| frente 2 | Dragonite (#149) | atacante | ★ Investida do Dragao, Furacao, Corte de Ar, Giro Brutal | nenhuma | Faixa de Poder | Baga de Cura |
| atrás | Gyarados (#130) | atacante | ★ Hidro Bomba, Furacao, Mastigada, Cabeca de Ferro | Moxie | Placa de Água | Baga de Cura |

## Hoenn

### Sidney — Elite 1 (Sombrio)

**Plano:** Ofensiva de Sombrio: Mightyena (Mastigada, Faixa de Poder) e Absol (Corte Noturno, Faixa de Poder) abrem; Shiftry fica atrás (defesa baixa, recebe metade do dano físico) com Troco e Faixa de Poder e Baga de Fogo.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Mightyena (#262) | atacante | ★ Mastigada, Presa de Gelo, Soco Surpresa, Mordida | Moxie | Faixa de Poder | sem baga |
| frente 2 | Absol (#359) | atacante | ★ Corte Noturno, Corte de Ar, Derrubar, Danca da Espada | nenhuma | Faixa de Poder | sem baga |
| atrás | Shiftry (#275) | atacante | ★ Troco, Lamina de Folha, Furacao, Dia Ensolarado | nenhuma | Faixa de Poder | Baga de Fogo |

### Phoebe — Elite 2 (Fantasma)

**Plano:** De controle de Fantasma: Banette (Garra Sombria, Faixa de Poder) e Dusclops (Chama Fatua, Colete Sólido) abrem; Sableye fica atrás (prepara o campo) com Bola Sombria e Faixa Focal e Baga Antiestado.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Banette (#354) | atacante | ★ Garra Sombria, Tiro de Lixo, Bola Sombria, Danca da Espada | nenhuma | Faixa de Poder | Baga de Cura |
| frente 2 | Dusclops (#356) | parede | Bola Sombria, Troco, Susto, ★ Chama Fatua | nenhuma | Colete Sólido | Baga de Cura |
| atrás | Sableye (#302) | suporte frágil | ★ Bola Sombria, Garra Sombria, Corte Noturno, Derrubar | nenhuma | Faixa Focal | Baga Antiestado |

### Glacia — Elite 3 (Gelo)

**Plano:** Muralha de Gelo: Sealeo (Raio de Gelo, Sobras) e Walrein (Pulso d'Agua, Sobras) abrem; Glalie fica atrás (prepara o campo) com Estalactite e Sobras e Baga de Fogo.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Sealeo (#364) | parede | ★ Raio de Gelo, Pulso d'Agua, Rolamento, Revolver d'Agua \* | Armadura | Sobras | Baga de Planta |
| frente 2 | Walrein (#365) | parede | ★ Pulso d'Agua, Raio de Gelo, Rolamento, Revolver d'Agua \* | Armadura | Sobras | Baga de Planta |
| atrás | Glalie (#362) | suporte | ★ Estalactite, Mastigada, Presa de Gelo, Cabecada | Regeneração | Sobras | Baga de Fogo |

### Drake — Elite 4 (Dragão)

**Plano:** Ofensiva de Dragão: Shelgon (Garra de Dragao, Faixa de Poder) e Salamence (Sopro do Dragao, Faixa de Poder) abrem; Altaria fica atrás (parede, recebe metade do dano físico) com Investida do Dragao e Colete Sólido e Baga de Cura.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Shelgon (#372) | atacante | ★ Garra de Dragao, Lanca-chamas, Mastigada, Cabecada Zen | nenhuma | Faixa de Poder | sem baga |
| frente 2 | Salamence (#373) | atacante | ★ Sopro do Dragao, Garra de Dragao, Lanca-chamas, Mastigada | Moxie | Faixa de Poder | Baga de Cura |
| atrás | Altaria (#334) | parede | ★ Investida do Dragao, Bicada, Pulso do Dragao, Explosao Lunar | Regeneração | Colete Sólido | Baga de Cura |

### Steven — Campeão (Aço)

**Plano:** De controle de Aço: Cradily (Poder Ancestral, Colete Sólido) e Metagross (Cabeca de Ferro, Faixa de Poder) abrem; Aggron fica atrás (prepara o campo) com Guincho e Sobras e Baga de Água.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Cradily (#346) | parede | ★ Poder Ancestral, Bola de Energia, Gigadreno, Salmoura | nenhuma | Colete Sólido | Baga de Cura |
| frente 2 | Metagross (#376) | atacante | ★ Cabeca de Ferro, Cabecada Zen, Psiquico, Canhao de Flash | nenhuma | Faixa de Poder | Baga de Fogo |
| atrás | Aggron (#306) | suporte | Cabeca de Ferro, Tumba de Rochas, Cauda de Ferro, ★ Guincho | Robustez | Sobras | Baga de Água |

## Sinnoh

### Aaron — Elite 1 (Inseto)

**Plano:** De controle de Inseto: Beautifly (Zumbido de Inseto, Faixa Focal) e Vespiquen (Toxico, Colete Sólido) abrem; Drapion fica atrás (prepara o campo) com Danca da Espada e Sobras e Baga Antiestado.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Beautifly (#267) | atacante frágil | ★ Zumbido de Inseto, Corte de Ar, Vento Prateado, Choque Venenoso | nenhuma | Faixa Focal | Baga de Fogo |
| frente 2 | Vespiquen (#416) | parede | Picada de Inseto, Corte de Ar, Talho, ★ Toxico | nenhuma | Colete Sólido | Baga de Fogo |
| atrás | Drapion (#452) | suporte | Choque Venenoso, Mastigada, Mordida, ★ Danca da Espada | nenhuma | Sobras | Baga Antiestado |

### Bertha — Elite 2 (Terra)

**Plano:** De controle de Terra: Gliscor (Danca da Espada, Sobras) e Golem (Terremoto, Faixa de Poder) abrem; Hippowdon fica atrás (prepara o campo) com Mastigada e Sobras e Baga de Água.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Gliscor (#472) | suporte | Golpe Envenenado, Corte Noturno, Derrubar, ★ Danca da Espada | Regeneração | Sobras | Baga de Água |
| frente 2 | Golem (#76) | atacante | ★ Terremoto, Lancamento de Rocha, Investida, Tumba de Rochas \* | Robustez | Faixa de Poder | Baga de Água |
| atrás | Hippowdon (#450) | suporte | ★ Mastigada, Terremoto, Mordida, Investida | nenhuma | Sobras | Baga de Água |

### Flint — Elite 3 (Fogo)

**Plano:** Ofensiva de Fogo: Magmortar (Lanca-chamas, Placa de Fogo) e Infernape (Brasa, Placa de Fogo) abrem; Flareon fica atrás (defesa baixa, recebe metade do dano físico) com Presa de Fogo e Placa de Fogo e Baga de Água.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Magmortar (#467) | atacante | ★ Lanca-chamas, Brasa, Dia Ensolarado, Cara Assustadora | Contágio | Placa de Fogo | Baga de Água |
| frente 2 | Infernape (#392) | atacante | ★ Brasa, Combate Corpo a Corpo, Arranhao, Carga de Chamas \* | Potência | Placa de Fogo | Baga de Água |
| atrás | Flareon (#136) | atacante | ★ Presa de Fogo, Mordida, Brasa, Investida | Potência | Placa de Fogo | Baga de Água |

### Lucian — Elite 4 (Psíquico)

**Plano:** Ofensiva de Psíquico: Alakazam (Psiquico, Faixa de Poder) e Girafarig (Raio Psiquico, Faixa de Poder) abrem; Bronzong fica atrás (prepara o campo) com Hipnose e Sobras e Baga de Fogo.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Alakazam (#65) | atacante | ★ Psiquico, Raio Psiquico, Reflexo, Recuperar | nenhuma | Faixa de Poder | Baga de Cura |
| frente 2 | Girafarig (#203) | atacante | ★ Raio Psiquico, Psiquico, Pisao, Agilidade | nenhuma | Faixa de Poder | sem baga |
| atrás | Bronzong (#437) | suporte | Confusao, Troco, Investida, ★ Hipnose | nenhuma | Sobras | Baga de Fogo |

### Cynthia — Campeão (Misto)

**Plano:** De controle de vários tipos: Spiritomb (Hipnose, Sobras) e Garchomp (Garra de Dragao, Faixa de Poder) abrem; Milotic fica atrás (prepara o campo) com Hidro Bomba e Sobras e Baga de Planta.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Spiritomb (#442) | suporte | Bola Sombria, Soco Surpresa, Pulso Sombrio, ★ Hipnose | nenhuma | Sobras | Baga Antiestado |
| frente 2 | Garchomp (#445) | atacante | ★ Garra de Dragao, Terraplanagem, Investida do Dragao, Mastigada | nenhuma | Faixa de Poder | Baga de Cura |
| atrás | Milotic (#350) | suporte | ★ Hidro Bomba, Beijo Drenante, Pulso d'Agua, Hipnose | nenhuma | Sobras | Baga de Planta |

## Unova

### Shauntal — Elite 1 (Fantasma)

**Plano:** De controle de Fantasma: Jellicent (Bola Sombria, Sobras) e Chandelure (Lanca-chamas, Placa de Fogo) abrem; Cofagrigus fica atrás (prepara o campo) com Chama Fatua e Sobras e Baga Antiestado.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Jellicent (#593) | parede | ★ Bola Sombria, Hidro Bomba, Salmoura, Recuperar | nenhuma | Sobras | Baga de Planta |
| frente 2 | Chandelure (#609) | atacante | ★ Lanca-chamas, Bola Sombria, Brasa, Chama Fatua | Contágio | Placa de Fogo | Baga de Água |
| atrás | Cofagrigus (#563) | suporte | Bola Sombria, Pulso Sombrio, Garra Sombria, ★ Chama Fatua | nenhuma | Sobras | Baga Antiestado |

### Grimsley — Elite 2 (Sombrio)

**Plano:** Ofensiva de Sombrio: Krookodile (Mastigada, Faixa de Poder) e Bisharp (Corte Noturno, Faixa de Poder) abrem; Liepard fica atrás (frágil, recebe metade do dano físico) com Mordida e Faixa Focal.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Krookodile (#553) | atacante | ★ Mastigada, Terremoto, Mordida, Cauda de Ferro | Moxie | Faixa de Poder | Baga de Água |
| frente 2 | Bisharp (#625) | atacante | ★ Corte Noturno, Cabeca de Ferro, Garantia, Danca da Espada | nenhuma | Faixa de Poder | Baga de Fogo |
| atrás | Liepard (#510) | atacante frágil | ★ Mordida, Corte Noturno, Brincadeira Bruta, Ataque Rapido | nenhuma | Faixa Focal | sem baga |

### Caitlin — Elite 3 (Psíquico)

**Plano:** De controle de Psíquico: Reuniclus (Psiquico, Faixa de Poder) e Gothitelle (Hipnose, Sobras) abrem; Musharna fica atrás (prepara o campo) com Charme e Sobras e Baga Antiestado.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Reuniclus (#579) | atacante | ★ Psiquico, Raio Psiquico, Confusao, Reflexo | nenhuma | Faixa de Poder | Baga de Cura |
| frente 2 | Gothitelle (#576) | suporte | Psiquico, Pancada, Raio Psiquico, ★ Hipnose | nenhuma | Sobras | Baga Antiestado |
| atrás | Musharna (#518) | suporte | Psiquico, Explosao Lunar, Raio Psiquico, ★ Charme | nenhuma | Sobras | Baga Antiestado |

### Marshal — Elite 4 (Lutador)

**Plano:** Ofensiva de Lutador: Sawk (Combate Corpo a Corpo, Faixa de Poder) e Conkeldurr (Superpoder, Faixa de Poder) abrem; Throh fica atrás (prepara o campo) com Quebra-Tijolo e Sobras e Baga Antiestado.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Sawk (#539) | atacante | ★ Combate Corpo a Corpo, Derrubar, Quebra-Tijolo, Esmagar Rocha | Robustez | Faixa de Poder | sem baga |
| frente 2 | Conkeldurr (#534) | atacante | ★ Superpoder, Gume de Pedra, Tapa, Lancamento de Rocha | Potência | Faixa de Poder | Baga de Cura |
| atrás | Throh (#538) | suporte | ★ Quebra-Tijolo, Giro Brutal, Rolamento, Proteger \* | nenhuma | Sobras | Baga Antiestado |

### Alder — Campeão (Misto)

**Plano:** Ofensiva de vários tipos: Escavalier (Zumbido de Inseto, Faixa de Poder) e Volcarona (Picada de Inseto, Faixa de Poder) abrem; Bouffalant fica atrás (prepara o campo) com Danca da Espada e Sobras e Baga Antiestado.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Escavalier (#589) | atacante | ★ Zumbido de Inseto, Cabeca de Ferro, Cabecada, Danca da Espada | nenhuma | Faixa de Poder | Baga de Fogo |
| frente 2 | Volcarona (#637) | atacante | ★ Picada de Inseto, Zumbido de Inseto, Brasa, Furacao | Contágio | Faixa de Poder | Baga de Água |
| atrás | Bouffalant (#626) | suporte | Investida, Megachifre, ★ Danca da Espada, Cara Assustadora | nenhuma | Sobras | Baga Antiestado |

## Kalos

### Malva — Elite 1 (Fogo)

**Plano:** Ofensiva de Fogo: Pyroar (Lanca-chamas, Placa de Fogo) e Houndoom (Presa de Fogo, Placa de Fogo) abrem; Talonflame fica atrás (prepara o campo) com Agilidade e Sobras e Baga de Água.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Pyroar (#668) | atacante | ★ Lanca-chamas, Cabecada, Poder da Terra, Presa de Fogo | Moxie | Placa de Fogo | Baga de Água |
| frente 2 | Houndoom (#229) | atacante | ★ Presa de Fogo, Lanca-chamas, Pulso Sombrio, Mastigada | nenhuma | Placa de Fogo | Baga de Água |
| atrás | Talonflame (#663) | suporte | Brasa, Ataque de Asa, Corte de Ar, ★ Agilidade | Contágio | Sobras | Baga de Água |

### Siebold — Elite 2 (Água)

**Plano:** Ofensiva de Água: Clawitzer (Hidro Bomba, Placa de Água) e Barbaracle (Raio de Bolhas, Placa de Água) abrem; Blastoise fica atrás (parede, recebe metade do dano físico) com Revolver d'Agua e Colete Sólido e Baga de Planta.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Clawitzer (#693) | atacante | ★ Hidro Bomba, Pulso do Dragao, Raio de Bolhas, Danca da Espada | nenhuma | Placa de Água | Baga de Planta |
| frente 2 | Barbaracle (#689) | atacante | ★ Raio de Bolhas, Gume de Pedra, Combate Corpo a Corpo, Quebra-Tijolo | Potência | Placa de Água | Baga de Planta |
| atrás | Blastoise (#9) | parede | ★ Revolver d'Agua, Hidro Bomba, Canhao de Flash, Raio de Bolhas | Regeneração | Colete Sólido | Baga de Planta |

### Wikstrom — Elite 3 (Aço)

**Plano:** Ofensiva de Aço: Scizor (Cabeca de Ferro, Faixa de Poder) e Escavalier (Zumbido de Inseto, Faixa de Poder) abrem; Aegislash fica atrás (parede, recebe metade do dano físico) com Danca da Espada e Colete Sólido e Baga de Fogo.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Scizor (#212) | atacante | ★ Cabeca de Ferro, Zumbido de Inseto, Talho, Danca da Espada | Potência | Faixa de Poder | Baga de Fogo |
| frente 2 | Escavalier (#589) | atacante | ★ Zumbido de Inseto, Cabeca de Ferro, Cabecada, Danca da Espada | nenhuma | Faixa de Poder | Baga de Fogo |
| atrás | Aegislash (#681) | parede | Cabeca de Ferro, Garra Sombria, Talho, ★ Danca da Espada | nenhuma | Colete Sólido | Baga de Fogo |

### Drasna — Elite 4 (Dragão)

**Plano:** De controle de Dragão: Dragalge (Toxico, Sobras) e Altaria (Investida do Dragao, Colete Sólido) abrem; Noivern fica atrás (prepara o campo) com Guincho e Sobras e Baga Antiestado.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Dragalge (#691) | suporte | Pulso do Dragao, Onda de Lodo, Hidro Bomba, ★ Toxico | Contágio | Sobras | Baga Antiestado |
| frente 2 | Altaria (#334) | parede | ★ Investida do Dragao, Bicada, Pulso do Dragao, Explosao Lunar | Regeneração | Colete Sólido | Baga de Cura |
| atrás | Noivern (#715) | suporte | Pulso do Dragao, Furacao, Estrondo Sonico, ★ Guincho | nenhuma | Sobras | Baga Antiestado |

### Diantha — Campeão (Misto)

**Plano:** De controle de vários tipos: Aurorus (Onda de Choque, Sobras) e Gardevoir (Psiquico, Faixa de Poder) abrem; Goodra fica atrás (prepara o campo) com Charme e Sobras e Baga Antiestado.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Aurorus (#699) | suporte | Lancamento de Rocha, Raio de Gelo, Investida, ★ Onda de Choque | Invocador | Sobras | Baga de Água |
| frente 2 | Gardevoir (#282) | atacante | ★ Psiquico, Explosao Lunar, Raio Psiquico, Confusao | nenhuma | Faixa de Poder | Baga de Cura |
| atrás | Goodra (#706) | suporte | Pulso do Dragao, Tiro de Lama, Sopro do Dragao, ★ Charme | Regeneração | Sobras | Baga Antiestado |

## Alola

### Molayne — Elite 1 (Aço)

**Plano:** Ofensiva de Aço: Magnezone (Canhao de Flash, Faixa de Poder) e Dugtrio (Terremoto, Faixa Focal) abrem; Klefki fica atrás (prepara o campo) com Garra de Metal e Sobras e Baga de Fogo.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Magnezone (#462) | atacante | ★ Canhao de Flash, Descarga, Triataque, Faisca | Potência | Faixa de Poder | Baga de Fogo |
| frente 2 | Dugtrio (#51) | atacante frágil | ★ Terremoto, Talho, Arranhao, Tapa de Lama \* | nenhuma | Faixa Focal | Baga de Água |
| atrás | Klefki (#707) | suporte | ★ Garra de Metal, Canhao de Flash, Brincadeira Bruta, Beijo Drenante | nenhuma | Sobras | Baga de Fogo |

### Olivia — Elite 2 (Pedra)

**Plano:** Ofensiva de Pedra: Golem (Lancamento de Rocha, Faixa de Poder) e Lycanroc (Gume de Pedra, Faixa de Poder) abrem; Probopass fica atrás (parede, recebe metade do dano físico) com Onda de Choque e Colete Sólido e Baga de Água.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Golem (#76) | atacante | ★ Lancamento de Rocha, Terremoto, Investida, Tumba de Rochas \* | Robustez | Faixa de Poder | Baga de Água |
| frente 2 | Lycanroc (#745) | atacante | ★ Gume de Pedra, Mastigada, Tumba de Rochas, Soco Surpresa | nenhuma | Faixa de Poder | Baga de Água |
| atrás | Probopass (#476) | parede | Gume de Pedra, Poder da Terra, Triataque, ★ Onda de Choque | Robustez | Colete Sólido | Baga de Água |

### Acerola — Elite 3 (Fantasma)

**Plano:** Ofensiva de Fantasma: Mimikyu (Garra Sombria, Faixa de Poder) e Dhelmise (Bola Sombria, Faixa de Poder) abrem; Palossand fica atrás (prepara o campo) com Hipnose e Sobras e Baga de Água.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Mimikyu (#778) | atacante | ★ Garra Sombria, Brincadeira Bruta, Talho, Investida | nenhuma | Faixa de Poder | sem baga |
| frente 2 | Dhelmise (#781) | atacante | ★ Bola Sombria, Bola de Energia, Gigadreno, Crescimento | nenhuma | Faixa de Poder | Baga de Fogo |
| atrás | Palossand (#770) | suporte | Bola Sombria, Poder da Terra, Pulso Sombrio, ★ Hipnose | nenhuma | Sobras | Baga de Água |

### Kahili — Elite 4 (Voador)

**Plano:** Ofensiva de Voador: Oricorio (Furacao, Faixa de Poder) e Toucannon (Bicada, Faixa de Poder) abrem; Skarmory fica atrás (parede, recebe metade do dano físico) com Ataque de Asa e Colete Especial e Baga de Fogo.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Oricorio (#741) | atacante | ★ Furacao, Pancada, Corte de Ar, Agilidade | nenhuma | Faixa de Poder | Baga de Água |
| frente 2 | Toucannon (#733) | atacante | ★ Bicada, Voz Ecoante, Esmagar Rocha, Guincho | Potência | Faixa de Poder | Baga de Cura |
| atrás | Skarmory (#227) | parede | ★ Ataque de Asa, Garra de Metal, Talho, Corte Noturno | Robustez | Colete Especial | Baga de Fogo |

### Professor Kukui — Campeão (Misto)

**Plano:** Ofensiva de vários tipos: Empoleon (Hidro Bomba, Placa de Água) e Incineroar (Lanca-chamas, Placa de Fogo) abrem; Braviary fica atrás (defesa baixa, recebe metade do dano físico) com Talho e Faixa de Poder e Baga de Cura.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Empoleon (#395) | atacante | ★ Hidro Bomba, Garra de Metal, Raio de Bolhas, Danca da Espada | nenhuma | Placa de Água | Baga de Cura |
| frente 2 | Incineroar (#727) | atacante | ★ Lanca-chamas, Mordida, Presa de Fogo, Brasa | Intimidar | Placa de Fogo | Baga de Água |
| atrás | Braviary (#628) | atacante | ★ Talho, Ataque de Asa, Superpoder, As Aereo | Potência | Faixa de Poder | Baga de Cura |

## Galar

### Marnie — Elite 1 (Sombrio)

**Plano:** Ofensiva de Sombrio: Morpeko (Mastigada, Faixa Focal) e Grimmsnarl (Jogo Sujo, Faixa de Poder) abrem; Liepard fica atrás (frágil, recebe metade do dano físico) com Corte Noturno e Faixa Focal.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Morpeko (#877) | atacante frágil | ★ Mastigada, Faisca, Ataque Rapido, Mordida | nenhuma | Faixa Focal | sem baga |
| frente 2 | Grimmsnarl (#861) | atacante | ★ Jogo Sujo, Brincadeira Bruta, Quebra-Espirito, Soco Surpresa | nenhuma | Faixa de Poder | Baga de Cura |
| atrás | Liepard (#510) | atacante frágil | ★ Corte Noturno, Brincadeira Bruta, Ataque Rapido, Mordida | nenhuma | Faixa Focal | sem baga |

### Hop — Elite 2 (Normal)

**Plano:** De controle de Normal: Snorlax (Pancada Corporal, Sobras) e Dubwool (Cabecada, Sobras) abrem; Cramorant fica atrás (prepara o campo) com Bicada e Sobras e Baga Antiestado.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Snorlax (#143) | parede | ★ Pancada Corporal, Cabecada, Investida \*, Proteger \* | Armadura | Sobras | Baga de Cura |
| frente 2 | Dubwool (#832) | suporte | ★ Cabecada, Investida, Rolamento \*, Proteger \* | nenhuma | Sobras | Baga Antiestado |
| atrás | Cramorant (#845) | suporte | ★ Bicada, Hidro Bomba, Revolver d'Agua, Pulso d'Agua \* | nenhuma | Sobras | Baga Antiestado |

### Bede — Elite 3 (Fada)

**Plano:** Ofensiva de Fada: Rapidash (Brasa, Placa de Fogo) e Gardevoir (Explosao Lunar, Faixa de Poder) abrem; Impidimp fica atrás (prepara o campo) com Brincadeira Bruta e Faixa Focal e Baga Antiestado.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Rapidash (#78) | atacante | ★ Brasa, Pisao, Carga de Chamas \*, Agilidade | Contágio | Placa de Fogo | Baga de Água |
| frente 2 | Gardevoir (#282) | atacante | ★ Explosao Lunar, Psiquico, Raio Psiquico, Confusao | nenhuma | Faixa de Poder | Baga de Cura |
| atrás | Impidimp (#859) | suporte frágil | ★ Brincadeira Bruta, Pulso Sombrio, Jogo Sujo, Soco Surpresa | nenhuma | Faixa Focal | Baga Antiestado |

### Allister — Elite 4 (Fantasma)

**Plano:** Ofensiva de Fantasma: Mimikyu (Garra Sombria, Faixa de Poder) e Gengar (Bola Sombria, Faixa de Poder) abrem; Cursola fica atrás (defesa baixa, recebe metade do dano físico) com Susto e Faixa de Poder e Baga de Cura.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Mimikyu (#778) | atacante | ★ Garra Sombria, Brincadeira Bruta, Talho, Investida | nenhuma | Faixa de Poder | sem baga |
| frente 2 | Gengar (#94) | atacante | ★ Bola Sombria, Onda de Lodo, Pulso Sombrio, Garra Sombria | nenhuma | Faixa de Poder | sem baga |
| atrás | Cursola (#864) | atacante | ★ Susto, Poder Ancestral, Investida, Pulso d'Agua \* | nenhuma | Faixa de Poder | Baga de Cura |

### Leon — Campeão (Misto)

**Plano:** Ofensiva de vários tipos: Cinderace (Carga de Chamas, Placa de Fogo) e Charizard (Lanca-chamas, Placa de Fogo) abrem; Dragapult fica atrás (defesa baixa, recebe metade do dano físico) com Investida do Dragao e Faixa de Poder e Baga de Cura.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Cinderace (#815) | atacante | ★ Carga de Chamas, Cabecada, Brasa, Agilidade | nenhuma | Placa de Fogo | Baga de Água |
| frente 2 | Charizard (#6) | atacante | ★ Lanca-chamas, Corte de Ar, Presa de Fogo, Brasa | nenhuma | Placa de Fogo | Baga de Água |
| atrás | Dragapult (#887) | atacante | ★ Investida do Dragao, Susto, Sopro do Dragao, Agilidade | nenhuma | Faixa de Poder | Baga de Cura |

## Paldea

### Rika — Elite 1 (Terra)

**Plano:** Muralha de Terra: Whiscash (Terremoto, Sobras) e Clodsire (Toxico, Sobras) abrem; Dugtrio fica atrás (frágil, recebe metade do dano físico) com Talho e Faixa Focal e Baga de Água.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Whiscash (#340) | parede | ★ Terremoto, Cauda Aquatica, Cabecada Zen, Pulso d'Agua | Regeneração | Sobras | Baga de Planta |
| frente 2 | Clodsire (#980) | parede | Terremoto, Golpe Envenenado, Megachifre, ★ Toxico | Armadura | Sobras | Baga de Água |
| atrás | Dugtrio (#51) | atacante frágil | ★ Talho, Terremoto, Arranhao, Tapa de Lama \* | nenhuma | Faixa Focal | Baga de Água |

### Poppy — Elite 2 (Aço)

**Plano:** Ofensiva de Aço: Magnezone (Canhao de Flash, Faixa de Poder) e Copperajah (Cabeca de Ferro, Faixa de Poder) abrem; Tinkaton fica atrás (parede, recebe metade do dano físico) com Guincho e Colete Sólido e Baga de Fogo.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Magnezone (#462) | atacante | ★ Canhao de Flash, Descarga, Triataque, Faisca | Potência | Faixa de Poder | Baga de Fogo |
| frente 2 | Copperajah (#879) | atacante | ★ Cabeca de Ferro, Terraplanagem, Superpoder, Brincadeira Bruta | Potência | Faixa de Poder | Baga de Fogo |
| atrás | Tinkaton (#959) | parede | Canhao de Flash, Brincadeira Bruta, Garra de Metal, ★ Guincho | nenhuma | Colete Sólido | Baga de Fogo |

### Larry — Elite 3 (Voador)

**Plano:** Ofensiva de Voador: Staraptor (Ataque de Asa, Faixa de Poder) e Flamigo (Corte de Ar, Faixa de Poder) abrem; Oricorio fica atrás (defesa baixa, recebe metade do dano físico) com Furacao e Faixa de Poder e Baga de Água.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Staraptor (#398) | atacante | ★ Ataque de Asa, Investida, Combate Corpo a Corpo, Agilidade | Potência | Faixa de Poder | sem baga |
| frente 2 | Flamigo (#973) | atacante | ★ Corte de Ar, Ataque de Asa, Quebra-Tijolo, Giro Brutal | nenhuma | Faixa de Poder | Baga de Cura |
| atrás | Oricorio (#741) | atacante | ★ Furacao, Pancada, Corte de Ar, Agilidade | nenhuma | Faixa de Poder | Baga de Água |

### Hassel — Elite 4 (Dragão)

**Plano:** Ofensiva de Dragão: Applin (Pulso do Dragao, Colete Especial) e Baxcalibur (Garra de Dragao, Faixa de Poder) abrem; Gible fica atrás (frágil, recebe metade do dano físico) com Investida do Dragao e Faixa Focal.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Applin (#840) | parede frágil | ★ Pulso do Dragao, Absorver, Susto, Proteger \* | Armadura | Colete Especial | Baga de Cura |
| frente 2 | Baxcalibur (#998) | atacante | ★ Garra de Dragao, Estalactite, Investida do Dragao, Raio de Gelo | nenhuma | Faixa de Poder | Baga de Cura |
| atrás | Gible (#443) | atacante frágil | ★ Investida do Dragao, Garra de Dragao, Terraplanagem, Talho | nenhuma | Faixa Focal | sem baga |

### Geeta — Campeão (Misto)

**Plano:** Ofensiva de vários tipos: Kingambit (Corte Noturno, Faixa de Poder) e Glimmora (Poder Ancestral, Faixa de Poder) abrem; Glimmet fica atrás (frágil, recebe metade do dano físico) com Lancamento de Rocha e Faixa Focal e Baga de Água.

| Posição | Pokémon | Papel | Golpes (★ assinatura) | Passiva | Item | Baga |
|---|---|---|---|---|---|---|
| frente 1 | Kingambit (#983) | atacante | ★ Corte Noturno, Cabeca de Ferro, Garantia, Danca da Espada | nenhuma | Faixa de Poder | Baga de Fogo |
| frente 2 | Glimmora (#970) | atacante | ★ Poder Ancestral, Onda de Lodo, Spray Acido, Lancamento de Rocha | nenhuma | Faixa de Poder | Baga de Água |
| atrás | Glimmet (#969) | atacante frágil | ★ Lancamento de Rocha, Poder Ancestral, Onda de Lodo, Spray Acido | nenhuma | Faixa Focal | Baga de Água |
