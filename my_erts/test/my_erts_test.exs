defmodule MyErtsTest do
  use ExUnit.Case
  doctest MyErts

  test "greets the world" do
    assert MyErts.hello() == :world
  end
end
