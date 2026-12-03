-- https://girondi.net/post/pandoc_notes/
Span = function(el)
  color = el.attributes['bgcolor']
  -- if no color attribute, return unchanged
  if color == nil then return el end
  
  if FORMAT:match 'latex' then
    -- remove color attributes
    el.attributes['background-color'] = nil
    -- encapsulate in latex code
    table.insert(
      el.content, 1,
      pandoc.RawInline('latex', '\\MyColorBox{'..color..'}{')
    )
    table.insert(
      el.content,
      pandoc.RawInline('latex', '}')
    )
    return el.content
  else
    -- for other format return unchanged
    return el
  end
end

