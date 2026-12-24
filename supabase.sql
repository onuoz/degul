-- 데굴데굴 눈사람 공개 랭킹 (GitHub Pages 판에서만 쓴다)
-- 표 하나와 함수 하나. 누구나 읽을 수 있고, 쓰기는 함수로만 한다.

create table if not exists public.degul_scores (
  id    text primary key,                                   -- 기기 비밀값의 sha256. 원래 값은 서버에 남지 않는다
  name  text not null check (char_length(name) between 1 and 12),
  h     numeric(7,3) not null check (h > 0 and h <= 600),   -- 눈사람 키(m)
  lv    smallint not null check (lv between 1 and 11),
  giant boolean not null default false,                     -- 대왕 트리까지 굴렸는지
  at    timestamptz not null default now()
);
comment on table public.degul_scores is '데굴데굴 눈사람 공개 랭킹. 기기마다 최고 기록 한 줄';

alter table public.degul_scores enable row level security;

drop policy if exists "degul scores are public" on public.degul_scores;
create policy "degul scores are public" on public.degul_scores
  for select to anon, authenticated using (true);

-- 표에 직접 쓰는 권한은 주지 않는다 (아래 함수만 쓸 수 있다)
revoke all on public.degul_scores from anon, authenticated;
grant select on public.degul_scores to anon, authenticated;

create index if not exists degul_scores_h_idx on public.degul_scores (h desc);

-- 한 기기의 최고 기록을 올린다. 더 높을 때만 기록이 바뀌고, 닉네임은 언제든 바뀐다.
create or replace function public.degul_submit(p_secret text, p_name text, p_h numeric, p_lv int, p_giant boolean)
returns table (id text, h numeric)
language plpgsql
security definer
set search_path = ''
as $$
#variable_conflict use_column
declare
  v_id   text;
  v_name text;
begin
  if p_secret is null or char_length(p_secret) < 32 or char_length(p_secret) > 64 then
    raise exception 'bad secret';
  end if;
  if p_h is null or p_h <= 0 or p_h > 600 or p_lv is null or p_lv < 1 or p_lv > 11 then
    raise exception 'bad score';
  end if;
  v_name := left(btrim(regexp_replace(coalesce(p_name, ''), '[[:cntrl:]<>]', '', 'g')), 12);
  if v_name = '' then
    v_name := '이름 없는 눈사람';
  end if;
  v_id := encode(sha256(convert_to(p_secret, 'UTF8')), 'hex');

  -- 장난으로 줄을 끝없이 늘리지 못하게 막는다
  if not exists (select 1 from public.degul_scores s where s.id = v_id)
     and (select count(*) from public.degul_scores) >= 5000 then
    raise exception 'ranking is full';
  end if;

  insert into public.degul_scores as s (id, name, h, lv, giant, at)
  values (v_id, v_name, round(p_h, 3), p_lv, coalesce(p_giant, false), now())
  on conflict on constraint degul_scores_pkey do update set
    name  = excluded.name,
    lv    = case when excluded.h > s.h then excluded.lv    else s.lv    end,
    giant = case when excluded.h > s.h then excluded.giant else s.giant end,
    at    = case when excluded.h > s.h then excluded.at    else s.at    end,
    h     = greatest(s.h, excluded.h);

  return query select s.id, s.h from public.degul_scores s where s.id = v_id;
end;
$$;

revoke all on function public.degul_submit(text, text, numeric, int, boolean) from public, anon, authenticated;
grant execute on function public.degul_submit(text, text, numeric, int, boolean) to anon, authenticated;

-- 되돌리려면
-- drop function if exists public.degul_submit(text, text, numeric, int, boolean);
-- drop table if exists public.degul_scores;
